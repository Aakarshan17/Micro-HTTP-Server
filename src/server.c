#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/stat.h>

#define PORT 8080
#define BUFFER_SIZE 4096
#define SMALL_BUFFER 512

void send_response(int client_socket, const char *status, const char *content_type, const char *body) {
    char response[BUFFER_SIZE];
    int body_length = strlen(body);

    snprintf(response, sizeof(response),
             "HTTP/1.1 %s\r\n"
             "Content-Type: %s\r\n"
             "Content-Length: %d\r\n"
             "Connection: close\r\n"
             "\r\n"
             "%s",
             status, content_type, body_length, body);

    send(client_socket, response, strlen(response), 0);
}

const char *get_content_type(const char *path) {
    const char *ext = strrchr(path, '.');

    if (!ext) return "text/plain";
    if (strcmp(ext, ".html") == 0) return "text/html";
    if (strcmp(ext, ".css") == 0) return "text/css";
    if (strcmp(ext, ".js") == 0) return "application/javascript";
    if (strcmp(ext, ".png") == 0) return "image/png";
    if (strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0) return "image/jpeg";

    return "application/octet-stream";
}

void serve_file(int client_socket, const char *file_path) {
    FILE *file = fopen(file_path, "rb");

    if (file == NULL) {
        FILE *not_found = fopen("www/404.html", "rb");
        if (not_found == NULL) {
            send_response(client_socket, "404 Not Found", "text/plain", "404 Not Found");
            return;
        }

        fseek(not_found, 0, SEEK_END);
        long size = ftell(not_found);
        rewind(not_found);

        char *body = malloc(size + 1);
        fread(body, 1, size, not_found);
        body[size] = '\0';
        fclose(not_found);

        char header[SMALL_BUFFER];
        snprintf(header, sizeof(header),
                 "HTTP/1.1 404 Not Found\r\n"
                 "Content-Type: text/html\r\n"
                 "Content-Length: %ld\r\n"
                 "Connection: close\r\n"
                 "\r\n", size);

        send(client_socket, header, strlen(header), 0);
        send(client_socket, body, size, 0);
        free(body);
        return;
    }

    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    rewind(file);

    char *file_data = malloc(file_size);
    fread(file_data, 1, file_size, file);
    fclose(file);

    const char *content_type = get_content_type(file_path);

    char header[SMALL_BUFFER];
    snprintf(header, sizeof(header),
             "HTTP/1.1 200 OK\r\n"
             "Content-Type: %s\r\n"
             "Content-Length: %ld\r\n"
             "Connection: close\r\n"
             "\r\n",
             content_type, file_size);

    send(client_socket, header, strlen(header), 0);
    send(client_socket, file_data, file_size, 0);

    free(file_data);
}

int main() {
    int server_fd, client_socket;
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    char buffer[BUFFER_SIZE] = {0};

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 10) < 0) {
        perror("Listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    printf("Server running on http://localhost:%d\n", PORT);

    while (1) {
        client_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t *)&addrlen);
        if (client_socket < 0) {
            perror("Accept failed");
            continue;
        }

        memset(buffer, 0, BUFFER_SIZE);
        read(client_socket, buffer, BUFFER_SIZE - 1);

        printf("\n--- Incoming Request ---\n%s\n", buffer);

        char method[16], path[256], version[32];
        sscanf(buffer, "%15s %255s %31s", method, path, version);

        printf("Method: %s\n", method);
        printf("Path: %s\n", path);
        printf("Version: %s\n", version);

        if (strcmp(method, "GET") != 0) {
            send_response(client_socket, "405 Method Not Allowed", "text/plain", "405 Method Not Allowed");
            close(client_socket);
            continue;
        }

        char full_path[512] = "www";

        if (strcmp(path, "/") == 0) {
            strcat(full_path, "/index.html");
        } else {
            strcat(full_path, path);
        }

        if (strstr(path, "..") != NULL) {
            send_response(client_socket, "400 Bad Request", "text/plain", "400 Bad Request");
            close(client_socket);
            continue;
        }

        serve_file(client_socket, full_path);
        close(client_socket);
    }

    close(server_fd);
    return 0;
}