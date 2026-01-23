// src/examples/custom/test_publisher/test_publisher.cpp

#include <px4_platform_common/log.h>
#include <px4_platform_common/px4_config.h>
#include <px4_platform_common/tasks.h>
#include <px4_platform_common/posix.h>
#include <uORB/uORB.h>
#include <uORB/topics/test_topic.h>
#include <string.h>

#include <signal.h>

// 全局变量
static volatile bool should_exit = false;

// 信号处理函数
static void sig_int_handler(int signum)
{
    PX4_INFO("Received signal %d, shutting down...", signum);
    should_exit = true;
}

// 注意：函数名必须与 MAIN 指定的完全一致
extern "C" __EXPORT int test_publisher_main(int argc, char *argv[]);

int test_publisher_main(int argc, char *argv[]) {
    PX4_INFO("Custom Test Publisher starting...");
    
    // 注册信号处理器
    signal(SIGINT, sig_int_handler);
    signal(SIGTERM, sig_int_handler);   // kill命令
    signal(SIGQUIT, sig_int_handler);   // Ctrl+

    // 检查参数
    if (argc < 2) {
        PX4_INFO("Usage: test_publisher <start|stop|status>");
        return 0;
    }
    
    if (strcmp(argv[1], "start") != 0) {
        PX4_INFO("Use 'test_publisher start' to begin publishing");
        return 0;
    }
    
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

    while (/*count < max_count && */!should_exit) {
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
        px4_usleep(1000000);
        
        count++;
    }
    
    PX4_INFO("Custom Test Publisher stopped after %d messages", count);
    return 0;
}
