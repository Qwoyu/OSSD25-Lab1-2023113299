/*
 * 实验内容一（UDP数据报收发及转发）——发送端（单消息版）
 *
 * 功能概述：
 * - 使用标准 UDP 套接字，将一条消息发送到“转发器主机”的某个 UDP 端口。
 * - 该消息随后由转发器转发给接收器主机，完成 A→B→C 的代理式转发流程。
 *
 * 运行环境：
 * - 操作系统：Linux（建议 Ubuntu/Debian/CentOS 等）
 * - 编译器：gcc
 *
 * 编译示例：
 *   gcc -O2 -Wall -o send_ip send_ip.c
 *
 * 运行示例：
 *   ./send_ip 192.168.1.102 12345 "Hello, this is a UDP datagram!"
 *   参数说明：
 *     192.168.1.102   —— 转发器主机（B）的 IP 地址
 *     12345           —— B 的监听端口
 *     引号中的字符串 —— 要发送的消息文本（可包含空格）
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

int main(int argc, char *argv[]) {
    // 参数校验：需要 3 个参数：目标IP、目标端口、消息
    if (argc < 4) {
        fprintf(stderr, "用法: %s <转发器IP> <转发器端口> <消息>\n", argv[0]);
        fprintf(stderr, "示例: %s 192.168.1.102 12345 \"Hello UDP\"\n", argv[0]);
        return 1;
    }

    const char *dest_ip = argv[1];
    int dest_port = atoi(argv[2]);
    if (dest_port <= 0 || dest_port > 65535) {
        fprintf(stderr, "端口无效: %d\n", dest_port);
        return 1;
    }

    // 处理支持包含空格的消息：将 argv[3..n] 拼接为一条字符串
    size_t total_len = 0;
    for (int i = 3; i < argc; i++) total_len += strlen(argv[i]) + 1; // 1 为空格或结尾\0
    char *message = (char *)malloc(total_len);
    if (!message) {
        perror("malloc");
        return 1;
    }
    message[0] = '\0';
    for (int i = 3; i < argc; i++) {
        strcat(message, argv[i]);
        if (i != argc - 1) strcat(message, " ");
    }

    // 创建 UDP 套接字
    int sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sockfd < 0) {
        perror("socket");
        free(message);
        return 1;
    }

    // 填充目标地址结构：IPv4、目标端口、目标 IP
    struct sockaddr_in dest_addr;
    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(dest_port);
    if (inet_pton(AF_INET, dest_ip, &dest_addr.sin_addr) != 1) {
        fprintf(stderr, "目标IP地址无效: %s\n", dest_ip);
        free(message);
        close(sockfd);
        return 1;
    }

    // 发送数据报
    ssize_t sent = sendto(sockfd, message, strlen(message), 0,
                          (struct sockaddr *)&dest_addr, sizeof(dest_addr));
    if (sent < 0) {
        perror("sendto");
        free(message);
        close(sockfd);
        return 1;
    }

    printf("已发送 %zd 字节到 %s:%d\n", sent, dest_ip, dest_port);

    // 资源释放
    free(message);
    close(sockfd);
    return 0;
}