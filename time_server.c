#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <time.h>

void signal_handler(int sig) {
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

void get_formatted_time(char *format, char *output) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    if (strcmp(format, "dd/mm/yyyy") == 0) strftime(output, 64, "%d/%m/%Y", tm_info);
    else if (strcmp(format, "dd/mm/yy") == 0) strftime(output, 64, "%d/%m/%y", tm_info);
    else if (strcmp(format, "mm/dd/yyyy") == 0) strftime(output, 64, "%m/%d/%Y", tm_info);
    else if (strcmp(format, "mm/dd/yy") == 0) strftime(output, 64, "%m/%d/%y", tm_info);
    else strcpy(output, "INVALID");
}

int main() {
    int listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int));
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(8080); 

    bind(listener, (struct sockaddr *)&addr, sizeof(addr));
    listen(listener, 10);
    signal(SIGCHLD, signal_handler);
    printf("Time Server running on port 8080...\n");

    while (1) {
        int client = accept(listener, NULL, NULL);
        if (fork() == 0) {
            close(listener);
            char buf[256];
            while (1) {
                memset(buf, 0, sizeof(buf));
                int len = recv(client, buf, sizeof(buf) - 1, 0);
                if (len <= 0) break;
                buf[strcspn(buf, "\r\n")] = 0;
                if (strlen(buf) == 0) continue;

                char cmd[32] = {0}, format[32] = {0};
                int n = sscanf(buf, "%s %s", cmd, format);
                if (n == 2 && strcmp(cmd, "GET_TIME") == 0) {
                    char time_res[64] = {0};
                    get_formatted_time(format, time_res);
                    if (strcmp(time_res, "INVALID") == 0) {
                        char *err = "Error: Invalid format.\n";
                        send(client, err, strlen(err), 0);
                    } else {
                        char final_out[128];
                        int s_len = snprintf(final_out, sizeof(final_out), "%s\n", time_res);
                        send(client, final_out, s_len, 0);
                    }
                } else {
                    char *err = "Error: Invalid command.\n";
                    send(client, err, strlen(err), 0);
                }
            }
            close(client);
            exit(0);
        }
        close(client);
    }
    return 0;
}