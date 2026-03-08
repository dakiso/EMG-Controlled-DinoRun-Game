/*
    * Copyright 2017, OYMotion Inc.
    * All rights reserved.
    *
    * Redistribution and use in source and binary forms, with or without
    * modification, are permitted provided that the following conditions
    * are met:
    *
    * 1. Redistributions of source code must retain the above copyright
    *    notice, this list of conditions and the following disclaimer.
    *
    * 2. Redistributions in binary form must reproduce the above copyright
    *    notice, this list of conditions and the following disclaimer in
    *    the documentation and/or other materials provided with the
    *    distribution.
    *
    * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
    * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
    * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
    * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
    * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
    * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
    * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
    * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
    * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
    * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
    * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH
    * DAMAGE.
    *
    */

    #if defined(ARDUINO) && ARDUINO >= 100
    #include "Arduino.h"
    #else
    #include "WProgram.h"
    #endif

    #include <EMGFilters.h>

    #define TIMING_DEBUG 1

    #define SensorInputPin A0 // input pin number

    EMGFilters myFilter;
    // discrete filters must works with fixed sample frequence
    // our emg filter only support "SAMPLE_FREQ_500HZ" or "SAMPLE_FREQ_1000HZ"
    // other sampleRate inputs will bypass all the EMG_FILTER
    int sampleRate = SAMPLE_FREQ_1000HZ;
    // For countries where power transmission is at 50 Hz
    // For countries where power transmission is at 60 Hz, need to change to
    // "NOTCH_FREQ_60HZ"
    // our emg filter only support 50Hz and 60Hz input
    // other inputs will bypass all the EMG_FILTER
    int humFreq = NOTCH_FREQ_50HZ;

    // Calibration:
    // put on the sensors, and release your muscles;
    // wait a few seconds, and select the max value as the threshold;
    // any value under threshold will be set to zero 
    // 基線を0に合わせる
    static int Threshold = 0;  // 可以适当提高这个值

    // 添加移动平均滤波相关参数
    #define MOVING_AVERAGE_SIZE 20  // 移动平均窗口大小，可根据需要调整
    int movingAverageBuffer[MOVING_AVERAGE_SIZE];  // 存储数据的环形缓冲区
    int bufferIndex = 0;            // 当前缓冲区位置
    int bufferSum = 0;              // 缓冲区数据总和
    bool bufferInitialized = false; // 缓冲区是否已初始化

    unsigned long timeStamp;
    unsigned long timeBudget;

    void setup() {
        /* add setup code here */
        myFilter.init(sampleRate, humFreq, true, true, true);

        // 初始化移动平均缓冲区
        for(int i = 0; i < MOVING_AVERAGE_SIZE; i++) {
            movingAverageBuffer[i] = 0;
        }
        bufferSum = 0;
        bufferIndex = 0;
        bufferInitialized = false;

        // open serial
        Serial.begin(115200);

        // setup for time cost measure
        // using micros()
        timeBudget = 1e6 / sampleRate;
        // micros will overflow and auto return to zero every 70 minutes
    }

    void loop() {
        static unsigned long lastSendTime = 0;
        static int sumValue = 0;
        static int sampleCount = 0;
        static int maxValue = 0;
        
        timeStamp = micros();
        int Value = analogRead(SensorInputPin);
        int DataAfterFilter = myFilter.update(Value);
        int envlope = sq(DataAfterFilter);
        // === 重要修改：去掉这里的阈值处理 ===
        // envlope = (envlope > Threshold) ? envlope : 0;  // 删除这一行
        
        // === 修改点1：添加移动平均滤波 ===
        // 1. 从缓冲区移除旧数据
        if (bufferInitialized) {
            bufferSum -= movingAverageBuffer[bufferIndex];
        }
        
        // 2. 添加新数据
        movingAverageBuffer[bufferIndex] = envlope;
        bufferSum += envlope;
        
        // 3. 更新缓冲区索引
        bufferIndex = (bufferIndex + 1) % MOVING_AVERAGE_SIZE;
        
        // 4. 如果缓冲区已填满，标记为已初始化
        if (bufferIndex == 0 && !bufferInitialized) {
            bufferInitialized = true;
        }
        
        // 5. 计算移动平均值
        int smoothedValue;
        if (bufferInitialized) {
            // 缓冲区已满，使用完整窗口
            smoothedValue = bufferSum / MOVING_AVERAGE_SIZE;
        } else {
            // 缓冲区未满，使用当前数据个数
            smoothedValue = bufferSum / bufferIndex;
        }
        
        // === 重要修改：在这里做阈值处理（滤波之后） ===
        smoothedValue = (smoothedValue > Threshold) ? smoothedValue : 0;
        
        // === 可选：添加死区确保完全静默 ===
        if (smoothedValue < 5) {  // 如果还有微小值，强制设为0
            smoothedValue = 0;
        }
        
        // === 修改点2：使用平滑后的数据进行统计 ===
        sumValue += smoothedValue;
        sampleCount++;
        if (smoothedValue > maxValue) maxValue = smoothedValue;
        
        // 20msごとにUnityに送信（UnityのUpdate()に合わせる）
        if (millis() - lastSendTime >= 20) {
            // 平均値または最大値を送信
            int avgValue = sumValue / sampleCount;
            
            // 選択肢1：平均値（滑らか）
            // Serial.println(avgValue);
            
            // 選択肢2：最大値（反応が鋭い）- 使用平滑后的最大值
            Serial.println(maxValue);
            
            // 選択肢3：平滑后的当前值（最稳定）
            // Serial.println(smoothedValue);
            
            // 選択肢4：平滑后的平均值
            // Serial.println(avgValue);
            
            // 選択肢5：平滑后的最大值和平滑后的平均值都发送（Unity端可以自行选择使用哪个）
            // Serial.print(smoothedValue);
            // Serial.print(",");
            // Serial.println(avgValue);
            
            // === 可选：调试输出，查看原始值和平滑值的对比 ===
            // static int rawMax = 0;
            // if (envlope > rawMax) rawMax = envlope;
            // Serial.print("Raw:");
            // Serial.print(rawMax);
            // Serial.print(", Smooth:");
            // Serial.println(maxValue);
            // rawMax = 0;
            
            // リセット
            sumValue = 0;
            sampleCount = 0;
            maxValue = 0;
            lastSendTime = millis();
        }

        /*------------end here---------------------*/
        // if less than timeBudget, then you still have (timeBudget - timeStamp) to
        // do your work
        delayMicroseconds(500);
        // if more than timeBudget, the sample rate need to reduce to
        // SAMPLE_FREQ_500HZ
    }