#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

void handle_http_client(int client) {
    char buf[1024];
    int len = recv(client, buf, sizeof(buf) - 1, 0);
    if (len > 0) {
        buf[len] = 0;
        printf("Process %d received request:\n%s\n", getpid(), buf);

        char *response = "HTTP/1.1 200 OK\r\n"
                         "Content-Type: text/html\r\n\r\n"
                         "<html><body><h1>Xin chao cac ban tu Prefork Server!</h1>"
                         "<p>Served by process PID: %d</p></body></html>";
        char final_res[512];
        sprintf(final_res, response, getpid());
        send(client, final_res, strlen(final_res), 0);
    }
    close(client);
}

int main() {
    int listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    
    // Cho phép dùng lại cổng nhanh chóng
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(9000);

    if (bind(listener, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind failed");
        return 1;
    }
    listen(listener, 10);

    int num_workers = 5; // Số lượng tiến trình con tạo trước
    printf("HTTP Preforking Server started with %d workers on port 9000...\n", num_workers);

    for (int i = 0; i < num_workers; i++) {
        if (fork() == 0) {
            // Các tiến trình con cùng chạy vòng lặp accept
            while (1) {
                int client = accept(listener, NULL, NULL);
                if (client < 0) continue;
                handle_http_client(client);
            }
        }
    }

    // Tiến trình cha chỉ việc đợi các con (hoặc ngủ)
    while (1) pause();

    return 0;
}