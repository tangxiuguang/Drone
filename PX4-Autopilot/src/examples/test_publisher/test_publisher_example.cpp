
/****************************************************************************
 *
 *   Copyright (C) 2015 Mark Charlebois. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 * 3. Neither the name PX4 nor the names of its contributors may be
 *    used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
 * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 ****************************************************************************/

/**
 * @file test_publisher_example.cpp
 * Example for Linux
 *
 * @author Mark Charlebois <charlebm@gmail.com>
 */

#include "test_publisher_example.h"
#include <px4_platform_common/time.h>
#include <uORB/uORB.h>
#include <uORB/topics/test_topic.h>
#include <unistd.h>
#include <stdio.h>
#include <px4_platform_common/log.h>
#include <px4_platform_common/px4_config.h>
#include <px4_platform_common/tasks.h>
#include <px4_platform_common/posix.h>
#include <string.h>
#include <px4_platform_common/app.h>
#include <px4_platform_common/init.h>

px4::AppState test_publisherExample::appState;

int test_publisherExample::main()
{
	appState.setRunning(true);

	// 声明消息
    struct test_topic_s test_msg = {};
    
    // 发布主题
    orb_advert_t test_topic_pub = orb_advertise(ORB_ID(test_topic), &test_msg);
    
    if (test_topic_pub == nullptr) {
        PX4_ERR("Failed to advertise test_topic");
        return -1;
    }
    
    PX4_INFO("Successfully advertised test_topic");
    
    int count = 0;
    //const int max_count = 10;  // 发布10次后停止

    while (/*count < max_count && */!appState.exitRequested()) {
        // 填充消息
        test_msg.timestamp = hrt_absolute_time();
        test_msg.id = count;
        test_msg.value = 3.14f * count;
        strncpy((char*)test_msg.name, "PX4_Custom_Test", sizeof(test_msg.name));
        test_msg.name[sizeof(test_msg.name) - 1] = '\0';  // 确保字符串终止
        test_msg.status = (count % 2 == 0);
        
        // 填充数组示例
        for (int i = 0; i < 4; i++) {
            test_msg.array[i] = count + i;
        }
        
        // 发布
        orb_publish(ORB_ID(test_topic), test_topic_pub, &test_msg);
        
        PX4_INFO("[Custom] Published: id=%d, value=%d, name=%s", 
                 test_msg.id, test_msg.value, test_msg.name);
        
        // 休眠1秒
        px4_sleep(1);
        
        count++;
    }
    if (test_topic_pub != nullptr) {
            orb_unadvertise(test_topic_pub);
            test_topic_pub = nullptr;
     }
     appState.setRunning(false);
    PX4_INFO("Custom Test Publisher stopped after %d messages", count);

	return 0;
}
