#include <stdio.h>
#include <stdlib.h>
#include <stdatomic.h>
#include <pthread.h>
#include <string.h>
#include <time.h>

#include "raylib.h"
#include "external/miniaudio.h"

#include "pitchDetection.h"
#include "display.h"
#include "utils.h"
#include "fft.h"

#define SCREEN_WIDTH (450)
#define SCREEN_HEIGHT (800)

#define WINDOW_TITLE "Tunner"
#define SCREEN_PAD 60

#define Q_FACTOR 0.7071067811865475f
#define FREQ_HIST_LEN 128
#define SAMPLE_RATE 44100 // Hz
#define FRAME_COUNT 4096
#define RING_FRAMES (SAMPLE_RATE * 2)  // 2 sec of buffer

#define QUEUE_CAPACITY 1


typedef struct _PitchDetectionData {
    Workplace *workplace;
    ma_bpf2 *filter;
    size_t index;
    float *input;
    float freq;
    float cent;
    float targetFreq;
    const char *targetNoteName;
    uint64_t latency_ns;
} PitchDetectionData;


typedef struct _ClassifierData {
    float *input;
    WorkplaceComplex *workplace;
} ClassifierData;


typedef struct _WorkerData {
    pthread_t id;
    Queue *queue;
    PitchDetectionData *pitchData;
    ClassifierData *classData;
} WorkerData;


typedef struct _AudioPipeline {
    ma_pcm_rb ring;
    Queue *queue[6];
    Queue *singleNoteQueue;
    Queue *classQueue;
    atomic_bool running;
    atomic_bool singleNote;
    atomic_bool noise;
} AudioPipeline;


static AudioPipeline userData;
static PitchDetectionData pitchDetectorsData[6];
static WorkerData workersData[6];

static PitchDetectionData singleDetectorData;
static WorkerData singleNoteWorkerData;

static ClassifierData classData;
static WorkerData classWorkerData;


void pitchDetectorInit(PitchDetectionData *detector)
{
    Workplace *workplace = workplace_init(FRAME_COUNT);
    if (workplace == NULL)
    {
        perror("Error initializing the workplace buffers");
        return;
    }
    detector->workplace = workplace;

    detector->freq = 0;
    detector->cent = 0;
}


void dataCallback(ma_device *pDevice, void *pOutput, const void *pInput, ma_uint32 frameCount)
{
    AudioPipeline *pipeline = (AudioPipeline *)pDevice->pUserData;

    float *input = (float *)pInput;
    size_t count = (frameCount < FRAME_COUNT) ? frameCount : FRAME_COUNT;

    if (input == NULL || frameCount == 0)
    {
        return;
    }

    ma_uint32 writableFrames;
    void *pWrite;
    size_t remaining = count;
    float *src = input;
    while (remaining > 0)
    {
        writableFrames = remaining;
        ma_result result = ma_pcm_rb_acquire_write(&pipeline->ring, &writableFrames, &pWrite);
        if (result != MA_SUCCESS || writableFrames == 0)
        {
            break;
        }
        memcpy(pWrite, src, writableFrames * sizeof(float));

        result = ma_pcm_rb_commit_write(&pipeline->ring, writableFrames);
        if (result != MA_SUCCESS)
        {
            break;
        }

        src += writableFrames;
        remaining -= writableFrames;

    }
}


void *dispacher(void *args)
{

    AudioPipeline *pipeline = (AudioPipeline *)args;

    float buf[FRAME_COUNT];
    size_t filled = 0;
    while (atomic_load(&pipeline->running))
    {

        size_t available = ma_pcm_rb_available_read(&pipeline->ring);
        size_t wanted = FRAME_COUNT - filled;

        if (available < wanted)
        {
            // skip until the buffer gets filled
            struct timespec ts = {0, 2 * 1000000}; /* 2 ms */
            nanosleep(&ts, NULL);
            continue;
        }

        void * pRead;
        ma_uint32 count = wanted;
        ma_result result = ma_pcm_rb_acquire_read(&pipeline->ring, &count, &pRead);
        if (result != MA_SUCCESS)
        {
            continue;
        }

        memcpy(buf + filled, pRead, count * sizeof(float));

        result = ma_pcm_rb_commit_read(&pipeline->ring, count);
        if (result != MA_SUCCESS) {
            continue;
        }

        filled += count;
        // Continue until the buffer is full
        if (filled < FRAME_COUNT)
        {
            continue;
        }

        printf("Start coping\n");
        uint64_t start = currentTime();

        // Always copy to the classifier
        Block block;
        memcpy(block.data, buf, FRAME_COUNT * sizeof(float));
        block.count = FRAME_COUNT;
        block.timestamp = currentTime();
        queuePush(pipeline->classQueue, &block);

        if (atomic_load(&pipeline->singleNote))
        {
            Block block;
            memcpy(block.data, buf, FRAME_COUNT * sizeof(float));
            block.count = FRAME_COUNT;
            block.timestamp = currentTime();
            queuePush(pipeline->singleNoteQueue, &block);
        }
        else
        {
            for (size_t i = 0; i < 6; i++)
            {
                Block block;
                memcpy(block.data, buf, FRAME_COUNT * sizeof(float));
                block.count = FRAME_COUNT;
                block.timestamp = currentTime();
                queuePush(pipeline->queue[i], &block);
            }
        }
        printf("End coping %llu\n", currentTime() - start);
        filled = 0;
    }

    return NULL;
}

void *detectPitch(void *args)
{
    WorkerData *workerData = (WorkerData *)args;
    Queue *queue = workerData->queue;
    PitchDetectionData* detectorData = workerData->pitchData;

    Block block;
    while (atomic_load(&userData.running))
    {
        if (atomic_load(&userData.noise))
        {
            continue;
        }

        if (queueGet(queue, &block, atomic_load(&userData.running)))
        {
            if (detectorData->filter != NULL)
            {
                ma_bpf2_process_pcm_frames(detectorData->filter, detectorData->workplace->buff0, block.data, block.count);
            }
            else {
                memcpy(detectorData->workplace->buff0, block.data, block.count * sizeof(float));
            }
            float currFreq = YINPitchDetectionSinglePass(detectorData->workplace->buff0, block.count, SAMPLE_RATE, detectorData->workplace);
            // float currFreq = autoCorrelationPitchDetection(detectorData->workplace->buff0, count, SAMPLE_RATE, detectorData->workplace);
            currFreq = isfinite(currFreq) ? currFreq : detectorData->freq;
            detectorData->freq = Lerp(detectorData->freq, currFreq, 0.9); // Smooth transitions
            float targetFreq = detectorData->targetFreq;
            if (isnan(targetFreq))
            {
                targetFreq = closestNote(detectorData->freq);
                detectorData->targetNoteName = noteName(targetFreq);
            }
            detectorData->cent = CENT(targetFreq, detectorData->freq);
            uint64_t end = currentTime();
            detectorData->latency_ns = end - block.timestamp;
            // printf("Start %llu, End %llu, Latency %llu\n", block.timestamp, end, detectorData->latency_ns);
        }
    }

    return NULL;
}

void *classifySound(void *args)
{

    WorkerData *workerData = (WorkerData *)args;
    Queue *queue = workerData->queue;
    ClassifierData* classData = workerData->classData;

    Block block;
    while (atomic_load(&userData.running))
    {
        if (queueGet(queue, &block, atomic_load(&userData.running)))
        {
            float2complex(block.data, classData->workplace->buff0, block.count);
            fftImplace(classData->workplace->buff0, block.count);
            spectrumSquare(classData->workplace->buff0, classData->workplace->buff1, block.count);
            size_t i_max = argmax(classData->workplace->buff1, block.count);
            float alpha = 0.1f * classData->workplace->buff1[i_max];

            int numPeaks = numRelMax(classData->workplace->buff1, alpha, block.count);
            printf("Number of peaks detected %d\n", numPeaks);
            printf("Max spectrum: %f pos: %zu\n", classData->workplace->buff1[i_max], i_max);

            if (numPeaks > 15)
            {
                // Multiple strings
                atomic_store(&userData.singleNote, false);
                atomic_store(&userData.noise, false);
            }
            else if (classData->workplace->buff1[i_max] < 1.0f)
            {
                // No sound
                atomic_store(&userData.noise, true);
            }
            else {
                // Single string
                atomic_store(&userData.singleNote, true);
                atomic_store(&userData.noise, false);
            }
        }
    }

    return NULL;
}


int main(void)
{
    pthread_t dispatcherId;
    memset(&userData, 0, sizeof(userData));

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    printf("Window init done\n");
    SetTargetFPS(60);
    printf("FPS set\n");

    static const int targetNote[6] = {
        28, 33, 38, 43, 47, 52
    };
    static const char *targetNoteName[6] = {
        "E2", "A2", "D3", "G3", "B3", "E4"
    };


    for (int i = 0; i < 6; i++)
    {
        float freq = powf(2.f, (targetNote[i] - 57.f) / 12.f) * A4_HZ;
        ma_bpf2_config config = ma_bpf2_config_init(ma_format_f32, 1, SAMPLE_RATE, freq, Q_FACTOR);
        ma_bpf2 *filter = malloc(sizeof(ma_bpf2));

        ma_result result = ma_bpf2_init(&config, NULL, filter);
        if (result != MA_SUCCESS)
        {
            perror("Error initializing the filter");
            return -1;
        }
        pitchDetectorsData[i].filter = filter;

        pitchDetectorInit(&pitchDetectorsData[i]);
        pitchDetectorsData[i].index = i;
        pitchDetectorsData[i].targetFreq = freq;
        pitchDetectorsData[i].targetNoteName = targetNoteName[i];

        Queue *q = malloc(sizeof(Queue));
        userData.queue[i] = q;

    }

    for (int i = 0; i < 6; i++) {
        printf("Filter %p, Freq %f\n", pitchDetectorsData[i].filter, pitchDetectorsData[i].targetFreq);
        printf("Filter %p, a1 %f, a2 %f\n", pitchDetectorsData[i].filter, pitchDetectorsData[i].filter->bq.a1.f32, pitchDetectorsData[i].filter->bq.a2.f32);
        printf("Filter %p, b0 %f, b1 %f, b2 %f\n", pitchDetectorsData[i].filter, pitchDetectorsData[i].filter->bq.b0.f32, pitchDetectorsData[i].filter->bq.b1.f32, pitchDetectorsData[i].filter->bq.b2.f32);
    }

    printf("thread data allocated\n");

   ma_context audioContext;
    if (ma_context_init(NULL, 0, NULL, &audioContext) != MA_SUCCESS)
    {
        perror("Error initializing the audio context");
        return -1;
    }
    printf("Context initialized\n");


    ma_result result = ma_pcm_rb_init(ma_format_f32, 1, RING_FRAMES, NULL, NULL, &userData.ring);
    if (result != MA_SUCCESS)
    {
        perror("Error creating the ring buffer");
        return -1;
    }

    ma_device_config audioConfig = ma_device_config_init(ma_device_type_capture);
    audioConfig.capture.format = ma_format_f32;
    audioConfig.capture.channels = 1;
    audioConfig.periodSizeInFrames = FRAME_COUNT;
    audioConfig.sampleRate = SAMPLE_RATE;
    audioConfig.pUserData = &userData;
    audioConfig.dataCallback = dataCallback;

    ma_device audioDevice;
    if (ma_device_init(&audioContext, &audioConfig, &audioDevice) != MA_SUCCESS)
    {
        perror("Error initializing the audio device");
        return -1;
    }
    printf("Device initialized\n");

    if (ma_device_start(&audioDevice) != MA_SUCCESS)
    {
        perror("Failed to start the audio device\n");
        return -1;
    }
    printf("Device started\n");

    atomic_store(&userData.running, true);
    atomic_store(&userData.noise, true);
    atomic_store(&userData.singleNote, false);
    // atomic_store(&userData.singleNote, true);
    Queue *q = malloc(sizeof(Queue));
    userData.singleNoteQueue = q;

    Queue *qClass = malloc(sizeof(Queue));
    userData.classQueue = qClass;

    for (int i = 0; i < 6; i++)
    {
        queueInit(userData.queue[i]);
        workersData[i].pitchData = &pitchDetectorsData[i];
        workersData[i].queue = userData.queue[i];
        workersData[i].classData = NULL;
        pthread_create(&workersData[i].id, NULL, detectPitch, &workersData[i]);
    }

    pitchDetectorInit(&singleDetectorData);
    singleDetectorData.index = -1;
    singleDetectorData.targetFreq = NAN;
    singleDetectorData.targetNoteName = NULL;

    queueInit(userData.singleNoteQueue);
    singleNoteWorkerData.pitchData = &singleDetectorData;
    singleNoteWorkerData.classData = NULL;
    singleNoteWorkerData.queue = userData.singleNoteQueue;
    pthread_create(&singleNoteWorkerData.id, NULL, detectPitch, &singleNoteWorkerData);


    classData.workplace = workplaceComplex_init(FRAME_COUNT);

    queueInit(userData.classQueue);
    classWorkerData.pitchData = NULL;
    classWorkerData.classData = &classData;
    classWorkerData.queue = userData.classQueue;
    pthread_create(&classWorkerData.id, NULL, classifySound, &classWorkerData);


    pthread_create(&dispatcherId, NULL, dispacher, &userData);


    const char fmt[] = "%s (%02.0f)";
    while (!WindowShouldClose())
    {
        BeginDrawing();

        DrawFPS(10, 10);

        ClearBackground(RAYWHITE);

        if (atomic_load(&userData.singleNote))
        {

            printf("Filter single note: latency %llu, freq %f, name: %s, cents: %f\n", singleDetectorData.latency_ns, singleDetectorData.freq, singleDetectorData.targetNoteName, singleDetectorData.cent);

            int sz = snprintf(NULL, 0, fmt, singleDetectorData.targetNoteName, singleDetectorData.cent);
            char buf[sz + 1]; // note + 1 for terminating null byte
            snprintf(buf, sizeof buf, fmt, singleDetectorData.targetNoteName, singleDetectorData.cent);

            int y = (SCREEN_HEIGHT - 2 * SCREEN_PAD) / 2 + SCREEN_PAD;
            displayFreq(SCREEN_WIDTH / 2, y, singleDetectorData.cent, buf);
        }
        else
        {
            for (int i = 0; i < 6; i++)
            {
                printf("Filter %d, latency %llu, freq %f, name: %s, cents: %f\n", i, pitchDetectorsData[i].latency_ns, pitchDetectorsData[i].freq, pitchDetectorsData[i].targetNoteName, pitchDetectorsData[i].cent);

                int sz = snprintf(NULL, 0, fmt, pitchDetectorsData[i].targetNoteName, pitchDetectorsData[i].cent);
                char buf[sz + 1]; // note + 1 for terminating null byte
                snprintf(buf, sizeof buf, fmt, pitchDetectorsData[i].targetNoteName, pitchDetectorsData[i].cent);

                int y = i * (SCREEN_HEIGHT - 2 * SCREEN_PAD) / 6 + SCREEN_PAD;
                displayFreq(SCREEN_WIDTH / 2, y, pitchDetectorsData[i].cent, buf);
            }
        }
        EndDrawing();

    }
    atomic_store(&userData.running, false);


    CloseWindow();
    printf("Window close\n");

    ma_device_uninit(&audioDevice);
    ma_context_uninit(&audioContext);
    ma_pcm_rb_uninit(&userData.ring);

    pthread_join(dispatcherId, NULL);

    pthread_mutex_lock(&singleNoteWorkerData.queue->mutex);
    pthread_cond_broadcast(&singleNoteWorkerData.queue->notEmpty);
    pthread_mutex_unlock(&singleNoteWorkerData.queue->mutex);
    queueUninit(singleNoteWorkerData.queue);
    free(singleNoteWorkerData.queue);

    pthread_join(singleNoteWorkerData.id, NULL);


    pthread_mutex_lock(&classWorkerData.queue->mutex);
    pthread_cond_broadcast(&classWorkerData.queue->notEmpty);
    pthread_mutex_unlock(&classWorkerData.queue->mutex);

    pthread_join(classWorkerData.id, NULL);

    workplaceComplex_uninit(classData.workplace);
    printf("workplace free\n");

    queueUninit(classWorkerData.queue);
    free(classWorkerData.queue);


    for (int i = 0; i < 6; i++)
    {
        pthread_mutex_lock(&workersData[i].queue->mutex);
        pthread_cond_broadcast(&workersData[i].queue->notEmpty);
        pthread_mutex_unlock(&workersData[i].queue->mutex);

        pthread_join(workersData[i].id, NULL);

        ma_bpf2_uninit(pitchDetectorsData[i].filter, NULL);
        printf("Filter free\n");
        workplace_uninit(pitchDetectorsData[i].workplace);
        printf("workplace free\n");
        free(pitchDetectorsData[i].filter);
        printf("filter pointer free\n");

        queueUninit(workersData[i].queue);
        free(workersData[i].queue);

    }

    return 0;
}
