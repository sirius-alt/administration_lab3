
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <thread>
#include <mutex>
#include <map>

#define PORT 9100
#define BUFFER_SIZE 4096
#define METRICS_FILE "/tmp/ebpf_metrics.txt"

std::mutex metrics_mutex;
long long process_creates = 0;

void parse_metrics_file() {
    std::lock_guard<std::mutex> lock(metrics_mutex);
    std::ifstream file(METRICS_FILE);
    if (!file.is_open()) return;
    std::string line;
    while (std::getline(file, line)) {
        size_t colon_pos = line.find(':');
        if (colon_pos != std::string::npos) {
            std::string value_str = line.substr(colon_pos + 1);
            size_t start = value_str.find_first_not_of(" \t");
            if (start != std::string::npos) {
                value_str = value_str.substr(start);
            }
            try {
                long long value = std::stoll(value_str);
                if (value > process_creates) {
                    process_creates = value;
                }
            }
            catch (...) {}
        }
    }
}

std::string generate_prometheus_response() {
    std::lock_guard<std::mutex> lock(metrics_mutex);
    std::stringstream ss;
    ss << "# HELP process_creates_total Total number of process creations detected by eBPF\n";
    ss << "# TYPE process_creates_total counter\n";
    ss << "process_creates_total " << process_creates << "\n";
    return ss.str();
}

void handle_client(int client_socket) {
    char buffer[BUFFER_SIZE];
    memset(buffer, 0, BUFFER_SIZE);
    int bytes_read = read(client_socket, buffer, BUFFER_SIZE - 1);
    if (bytes_read <= 0) {
        close(client_socket);
        return;
    }
    std::string request(buffer);
    if (request.find("GET /metrics") != std::string::npos) {
        parse_metrics_file();
        std::string response_body = generate_prometheus_response();
        std::stringstream response;
        response << "HTTP/1.1 200 OK\r\n";
        response << "Content-Type: text/plain; version=0.0.4; charset=utf-8\r\n";
        response << "Content-Length: " << response_body.length() << "\r\n";
        response << "\r\n";
        response << response_body;
        std::string response_str = response.str();
        send(client_socket, response_str.c_str(), response_str.length(), 0);
    }
    else if (request.find("GET /") != std::string::npos) {
        std::string html = "<html><body><h1>eBPF Exporter</h1><p><a href=\"/metrics\">Metrics</a></p></body></html>";
        std::stringstream response;
        response << "HTTP/1.1 200 OK\r\n";
        response << "Content-Type: text/html\r\n";
        response << "Content-Length: " << html.length() << "\r\n";
        response << "\r\n";
        response << html;
        std::string response_str = response.str();
        send(client_socket, response_str.c_str(), response_str.length(), 0);
    }
    else {
        std::string not_found = "HTTP/1.1 404 Not Found\r\n\r\n";
        send(client_socket, not_found.c_str(), strlen(not_found.c_str()), 0);
    }
    close(client_socket);
}

int main() {
    std::cout << "eBPF Exporter запускается на порту " << PORT << std::endl;
    std::cout << "Файл метрик: " << METRICS_FILE << std::endl;
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        std::cerr << "Ошибка создания сокета" << std::endl;
        return 1;
    }
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        std::cerr << "Ошибка привязки к порту " << PORT << std::endl;
        close(server_socket);
        return 1;
    }
    if (listen(server_socket, 10) < 0) {
        std::cerr << "Ошибка прослушивания" << std::endl;
        close(server_socket);
        return 1;
    }
    std::cout << "Сервер запущен. Prometheus: http://localhost:" << PORT << "/metrics" << std::endl;
    while (true) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &client_len);
        if (client_socket < 0) continue;
        std::thread(handle_client, client_socket).detach();
    }
    close(server_socket);
    return 0;
}

