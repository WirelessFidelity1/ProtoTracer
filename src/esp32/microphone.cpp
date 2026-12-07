#if defined(ARDUINO_ARCH_ESP32)
#include "ExternalDevices/Sensors/Microphone/MicrophoneFourier_MAX9814.h"
#include <esp_timer.h>

IntervalTimer MicrophoneFourier::sampleTimer;
TimeStep MicrophoneFourier::timeStep(60);
uint16_t MicrophoneFourier::frequencyBins[OutputBins];
uint16_t MicrophoneFourier::samples=0, MicrophoneFourier::samplesStorage=0;
float MicrophoneFourier::refreshRate=60;
bool MicrophoneFourier::samplesReady=false;

namespace {
TaskHandle_t samplerTask=nullptr;
// Task notifications hand each completed buffer to the renderer, then park the
// sampler until FFT consumption finishes. No analogRead or FFT runs in an ISR.
portMUX_TYPE sampleMux=portMUX_INITIALIZER_UNLOCKED;
}

void MicrophoneFourier::SamplerCallback() {
    int value=analogRead(pin);
    inputSamp[samples*2]=float(value)-2048.0f;
    inputSamp[samples*2+1]=0;
    inputStorage[samples++]=value;
}

void MicrophoneFourier::StartSampler() {
    portENTER_CRITICAL(&sampleMux);
    samplesReady=false;
    portEXIT_CRITICAL(&sampleMux);
    if (samplerTask) xTaskNotifyGive(samplerTask);
}

void MicrophoneFourier::Initialize(uint8_t inputPin,uint16_t rate,float lowDB,float highDB,float refresh) {
    pin=inputPin; sampleRate=rate; minDB=lowDB; maxDB=highDB; refreshRate=refresh;
    threshold=0;
    pinMode(pin,INPUT); analogReadResolution(12);
    timeStep.SetFrequency(refresh);
    BaseType_t result=xTaskCreatePinnedToCore([](void*) {
        for (;;) {
            ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
            samples=0;
            int64_t deadline=esp_timer_get_time();
            for (unsigned i=0;i<FFTSize;++i) {
                SamplerCallback();
                deadline+=1000000/sampleRate;
                int64_t remaining=deadline-esp_timer_get_time();
                if (remaining>0) delayMicroseconds(unsigned(remaining));
            }
            portENTER_CRITICAL(&sampleMux);
            samplesReady=true;
            portEXIT_CRITICAL(&sampleMux);
            vTaskDelay(1);
        }
    },"microphone",4096,nullptr,1,&samplerTask,0);
    isInitialized=result==pdPASS;
    if (isInitialized) StartSampler();
    else Serial.println("Microphone task allocation failed");
}

void MicrophoneFourier::Reset() {}

void MicrophoneFourier::Update() {
    portENTER_CRITICAL(&sampleMux);
    bool ready=samplesReady;
    portEXIT_CRITICAL(&sampleMux);
    if (!ready) return;
    fft.Radix2FFT(inputSamp);
    fft.ComplexMagnitude(inputSamp,outputMagn);
    float average=0;
    for (unsigned i=0;i<FFTSize;++i) average+=inputStorage[i];
    average/=FFTSize;
    float energy=0;
    for (unsigned i=0;i<FFTSize;++i) {
        float centered=inputStorage[i]-average;
        energy+=centered*centered;
    }
    threshold=constrain(sqrtf(energy/FFTSize)/600.0f,0.0f,1.0f);
    for (unsigned i=0;i<OutputBins;++i) {
        float db=20.0f*log10f(fmaxf(outputMagn[i],1e-6f));
        outputData[i]=constrain((db-minDB)/(maxDB-minDB),0.0f,1.0f);
        outputDataFilt[i]=fftFilters[i].Filter(outputData[i]);
    }
    StartSampler();
}

#endif
