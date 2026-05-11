#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

void signal_handler(int sig) {
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

int check_login(char *user, char *pass) {
    FILE *f = fopen("users.txt", "r");
    if (f == NULL) return 0;
    char u[32], p[32];
    while (fscanf(f, "%s %s", u, p) != EOF) {
        if (strcmp(user, u) == 0 && strcmp(pass, p) == 0) {
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

int main() {
    int listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(8080);

    bind(listener, (struct sockaddr *)&addr, sizeof(addr));
    listen(listener, 5);
    signal(SIGCHLD, signal_handler);

    printf("Telnet Server is running on port 8080...\n");

    while (1) {
        int client = accept(listener, NULL, NULL);
        if (fork() == 0) {
            close(listener);
            char buf[256], user[32], pass[32];
            char tmp[512];
            // Bước 1: Xác thực
            char *msg = "Please login (user pass): ";
            send(client, msg, strlen(msg), 0);
            
            int len = recv(client, buf, sizeof(buf) - 1, 0);
            buf[len] = 0;
            sscanf(buf, "%s %s", user, pass);

            if (check_login(user, pass)) {
                char *ok_msg = "Login successful. Enter command:\n";
                send(client, ok_msg, strlen(ok_msg), 0);

                // Bước 2: Nhận lệnh và thực thi
                while (1) {
                    len = recv(client, buf, sizeof(buf) - 1, 0);
                    if (len <= 0) break;
                    buf[len] = 0;
                    
                    // Xóa ký tự xuống dòng nếu có
                    if (buf[len-1] == '\n') buf[len-1] = 0;
                    if (buf[len-1] == '\r') buf[len-1] = 0;
                    // Thực thi lệnh và chuyển hướng ra file out.txt
                    snprintf(tmp, sizeof(tmp), "%s > out.txt 2>&1", buf);
                    system(tmp);

                    // Đọc kết quả từ file và gửi lại cho client
                    FILE *f = fopen("out.txt", "rb");
                    while ((len = fread(tmp, 1, sizeof(tmp), f)) > 0) {
                        send(client, tmp, len, 0);
                    }
                    fclose(f);
                }
            } else {
                char *err_msg = "Login failed. Disconnecting.\n";
                send(client, err_msg, strlen(err_msg), 0);
            }
            close(client);
            exit(0);
        }
        close(client);
    }
    return 0;
}