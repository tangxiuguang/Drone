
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
 * @file test_subscriber_example.cpp
 * Example for Linux
 *
 * @author Mark Charlebois <charlebm@gmail.com>
 */

#include "test_subscriber_example.h"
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

px4::AppState test_subscriberExample::appState;

int test_subscriberExample::main()
{
	appState.setRunning(true);

	PX4_INFO("Test Subscriber starting...");
    
    
    // 解析命令行参数
    //int ch;
    int subscription_rate = 1;  // 默认1Hz
    //const char *option_str = "r:";  // -r 设置订阅频率
    
    //int myoptind = 1;
    //const char *myoptarg = nullptr;
    #if 0
    while ((ch = px4_getopt(argc, argv, option_str, &myoptind, &myoptarg)) != EOF) {
        switch (ch) {
            case 'r':
                subscription_rate = atoi(myoptarg);
                if (subscription_rate < 1) subscription_rate = 1;
                if (subscription_rate > 100) subscription_rate = 100;
                break;
            default:
                PX4_INFO("Unknown option: %c", ch);
                break;
        }
    }
    #endif
    
    #if 0
    // 检查是否需要显示帮助
    if (argc > 1 && (strcmp(argv[1], "help") == 0 || strcmp(argv[1], "-h") == 0)) {
        PX4_INFO("Usage: test_subscriber [start] [-r rate_hz]");
        PX4_INFO("Options:");
        PX4_INFO("  start          Start subscriber (default)");
        PX4_INFO("  -r <rate>      Subscription rate in Hz (1-100, default: 1)");
        PX4_INFO("  stop           Stop subscriber");
        PX4_INFO("  status         Show status");
        PX4_INFO("");
        PX4_INFO("Example:");
        PX4_INFO("  test_subscriber start -r 10  # Subscribe at 10Hz");
        return 0;
    }
    #endif
    
    // 订阅test_topic主题
    int test_topic_sub = orb_subscribe(ORB_ID(test_topic));
    
    if (test_topic_sub < 0) {
        PX4_ERR("Failed to subscribe to test_topic (error: %d)", test_topic_sub);
        return -1;
    }
    
    PX4_INFO("Successfully subscribed to test_topic");
    PX4_INFO("Subscription rate: %d Hz", subscription_rate);
    PX4_INFO("Press Ctrl+C to exit");
    
    // 设置订阅频率
    orb_set_interval(test_topic_sub, 1000 / subscription_rate); // 毫秒
    
    // 初始化消息结构
    struct test_topic_s test_msg;
    memset(&test_msg, 0, sizeof(test_msg));
    
    // 上一次消息的时间戳
    hrt_abstime last_print_time = 0;
    const hrt_abstime print_interval = 1000000; // 1秒打印一次
    
    int message_count = 0;
    hrt_abstime start_time = hrt_absolute_time();
    
    PX4_INFO("Waiting for messages...");
    
    // 主循环
    while (!appState.exitRequested()) {
        // 检查是否有新消息（非阻塞方式）
        bool updated = false;
        orb_check(test_topic_sub, &updated);
        
        if (updated) {
            // 获取最新消息
            orb_copy(ORB_ID(test_topic), test_topic_sub, &test_msg);
            
            message_count++;
            hrt_abstime current_time = hrt_absolute_time();
            
            // 每秒打印一次最新消息
            if (current_time - last_print_time > print_interval) {
                float elapsed_sec = (current_time - start_time) / 1e6f;
                float message_rate = message_count / elapsed_sec;
                
                PX4_INFO("[Subscriber] Received %d messages (%.1f Hz)", 
                         message_count, (double)message_rate);
                PX4_INFO("  Latest message:");
                PX4_INFO("    ID:      %d", test_msg.id);
                PX4_INFO("    Value:   %.2f", (double)test_msg.value);
                PX4_INFO("    Name:    %s", test_msg.name);
                PX4_INFO("    Status:  %s", test_msg.status ? "true" : "false");
                PX4_INFO("    Array:   [%d, %d, %d, %d]", 
                         test_msg.array[0], test_msg.array[1], 
                         test_msg.array[2], test_msg.array[3]);
                PX4_INFO("    Age:     %.3f ms", 
                         (double)((current_time - test_msg.timestamp) / 1000.0f));
                
                last_print_time = current_time;
            }
        }
        
        // 分段休眠以便及时响应退出信号
        for (int i = 0; i < 10 && !appState.exitRequested(); i++) {
            px4_sleep(5); // 10ms
        }
    }
    
    // 清理：取消订阅
    orb_unsubscribe(test_topic_sub);
    
    // 计算统计信息
    hrt_abstime end_time = hrt_absolute_time();
    float elapsed_sec = (end_time - start_time) / 1e6f;
    
    if (elapsed_sec > 0) {
        float avg_rate = message_count / elapsed_sec;
        PX4_INFO("Subscriber stopped");
        PX4_INFO("Total messages received: %d", message_count);
        PX4_INFO("Average rate: %.2f Hz", (double)avg_rate);
        PX4_INFO("Runtime: %.2f seconds", (double)elapsed_sec);
    } else {
        PX4_INFO("Subscriber stopped (no messages received)");
    }
     appState.setRunning(false);
    //PX4_INFO("Custom Test Subscriber stopped after %d messages", count);

	return 0;
}
