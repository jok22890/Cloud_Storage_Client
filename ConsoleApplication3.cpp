#include <boost/asio/ip/tcp.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <iostream>
#include <filesystem>
#include <fstream>
#include <string>
#include <clocale>

namespace asio = boost::asio;
namespace beast = boost::beast;
namespace http = beast::http;
namespace fs = std::filesystem;
using tcp = asio::ip::tcp;

bool upload_file(const fs::path& LOCAL_DIR,const fs::path& file_path, const std::string& host, const std::string& port)
{
    try
    {
        asio::io_context ioc;
        tcp::resolver resolver(ioc);
        beast::tcp_stream stream(ioc);

        auto const results = resolver.resolve(host, port);
        stream.connect(results);

        std::ifstream ifs(file_path, std::ios::binary);

        if (!ifs.is_open())
        {
            std::cerr << "[-] Не удалось открыть файл: " << file_path << std::endl;
            return false;
        }

        fs::path relative_path = fs::relative(file_path, LOCAL_DIR);
        std::string file_content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
        ifs.close();

        http::request<http::string_body> req{ http::verb::post, "/upload", 11 };
        req.set(http::field::host, host);
        req.set(http::field::user_agent, "Beast Cloud Client");
        req.set("X-File-Path", relative_path.generic_string());

        req.set(http::field::content_type, "application/octet-stream");
        req.body() = std::move(file_content);
        req.prepare_payload();

        http::write(stream, req);

        beast::flat_buffer buffer;
        http::response<http::string_body> res;
        http::read(stream, buffer, res);

        if (res.result() == http::status::ok) {
            std::cout << "[+] Успешно загружен: " << relative_path.generic_string() << std::endl;
            return true;
        }
        else {
            std::cerr << "[-] Ошибка сервера для " << relative_path.generic_string() << ": " << res.body() << std::endl;
            return false;
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "[-] Ошибка сети при отправке " << file_path.filename() << ": " << e.what() << std::endl;
        return false;
    }
}

int main() {
   
    setlocale(LC_ALL, "Russian");
    
    std::string server_ip = "127.0.0.1";
    std::string server_port = "8080";

    fs::path LOCAL_DIR = fs::current_path() / "my_cloud_files";


    if (!fs::exists(LOCAL_DIR)) {
        fs::create_directories(LOCAL_DIR);
        std::cout << "Создана локальная папка: " << fs::absolute(LOCAL_DIR) << std::endl;
        std::cout << "Положите туда файлы и запустите клиент снова." << std::endl;
        return 0;
    }

    std::cout << "Сканирование папки: " << fs::absolute(LOCAL_DIR) << "...\n" << std::endl;

    int success_count = 0;
    int total_count = 0;

    for (const auto entry : fs::recursive_directory_iterator(LOCAL_DIR))
    {
        if (fs::is_regular_file(entry.path()))
        {
            total_count++;
            std::cout << "[*] Найдено: " << entry.path().filename() << " -> отправка...";
            if (upload_file(LOCAL_DIR, entry.path(), server_ip, server_port)) {
                success_count++;
            }
        }
    }
    std::cout << "\n=== Синхронизация завершена ===" << std::endl;
    std::cout << "Всего найдено файлов: " << total_count << std::endl;
    std::cout << "Успешно отправлено: " << success_count << std::endl;
    return 0;
}
