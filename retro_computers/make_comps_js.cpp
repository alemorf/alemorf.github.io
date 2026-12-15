// Copyright 9-Dec-2026 Alemorf, aleksey.f.morozov@yandex.ru
// AS IS

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <map>
#include <string>
#include <string_view>
#include <vector>
#include <cstdint>
#include <stdexcept>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

typedef std::vector<std::pair<std::string, std::string>> Articles;

class MakeCompsJsState {
public:
    static constexpr auto output_file_name = "comps.js";
    static constexpr auto retro_computers_repository_path = "../../retro_computers";

    void Start();

private:
    std::string out;
    std::map<std::string, std::string> comp_names;

    void MakeLevel(uint32_t deep, const fs::path &upPath, const fs::path &relPath, bool photo_dir);
};

static std::string LoadFile(const fs::path &file_name) {
    std::ifstream file(file_name, std::ios::binary);
    if (!file)
        throw std::runtime_error("Can't open file " + file_name.generic_string());
    std::ostringstream ss;
    ss << file.rdbuf();
    if (file.bad())
        throw std::runtime_error("Can't read file " + file_name.generic_string());
    return ss.str();
}

static void SaveFile(const fs::path &file_name, std::string_view data) {
    std::ofstream file(file_name, std::ios::binary);
    if (!file || !file.write(data.data(), static_cast<std::streamsize>(data.size())))
        throw std::runtime_error("Can't write file " + file_name.generic_string());
}

static std::string QuoteJs(const std::string &source) {
    static const char abc[] = "0123456789ABCDEF";
    std::string out;
    out.reserve(source.size() * 4 + 2);
    out += '"';
    for (auto c : source) {
        const uint8_t code = static_cast<unsigned char>(c);
        if (code < 32 || c == '"' || c == '\\') {
            out += "\\x";
            out += abc[code >> 4u];
            out += abc[code & 0x0Fu];
        } else {
            out += c;
        }
    }
    out += '"';
    return out;
}

void MakeCompsJsState::Start() {
    std::cout << "Make " << output_file_name << std::endl;

    out.reserve(1024 * 1024);
    out = "const comps={\n";
    out += "dir:1,\n";
    MakeLevel(0, retro_computers_repository_path, "", false);
    out += "links:{\n";
    for (const auto &i : comp_names) {
        out += QuoteJs(i.first);
        out += ":";
        out += QuoteJs(i.second);
        out += ",\n";
    }
    out += "},\n";
    out += "};\n";

    SaveFile(output_file_name, out);
}

static void CheckHtml(const std::string &html, const fs::path &to_name, const char *text) {
    if (html.find(text) == std::string::npos)
        throw std::runtime_error(std::string("No ") + text + " in file " + to_name.generic_string());
}

static std::string PrepareHtml(std::string html, const fs::path &to_name, const std::string &rel_path,
                               Articles &articles) {
    CheckHtml(html, to_name, "<!DOCTYPE html>");
    CheckHtml(html, to_name, "<meta charset=\"utf-8\">");
    CheckHtml(html, to_name, "</head>");
    CheckHtml(html, to_name, "<body");
    CheckHtml(html, to_name, "</body>");
    CheckHtml(html, to_name, "</html>");

    // Вырезать заголовок
    static constexpr std::string_view open = "<h1>", close = "</h1>";
    const auto p0 = html.find(open);
    const auto p1 = (p0 != std::string::npos) ? html.find(close, p0 + open.size()) : std::string::npos;
    if (p1 == std::string::npos || p1 == p0 + open.size())
        throw std::runtime_error("No title in file " + to_name.generic_string());
    std::string title = html.substr(p0 + open.size(), p1 - p0 - open.size());
    html.erase(p0, p1 - p0 + close.size());

    // Добавить в перечень статей
    articles.emplace_back(to_name.generic_string(), title);

    html.insert(p0, "<script>StartPage(" + QuoteJs(title) + ")</script>\n");

    static const std::string head = "<head>\n";
    const auto p2 = html.find(head);
    if (p2 == std::string::npos)
        throw std::runtime_error("No " + head + " in file " + to_name.generic_string());    

    html.insert(p2 + head.size(), "<link href=\"" + rel_path + "style.css\" rel=\"stylesheet\" type=\"text/css\">\n"
                                  "<script src=\"" + rel_path +"common.js\"></script>\n");

    return html;
}

static void CopyAndPrepareHtmlFile(const fs::path &from_name, const fs::path &to_name, const std::string &rel_path,
                                   Articles &articles, bool prepare_html = false) {
    std::string content = LoadFile(from_name);

    if (prepare_html)
        content = PrepareHtml(std::move(content), to_name, rel_path, articles);

    std::error_code ec;
    const auto status = fs::symlink_status(to_name, ec);
    if (!ec) {
        if (fs::is_directory(status)) {
            fs::remove_all(to_name);
        } else {
            // Лишний раз не копируем
            std::string existing = LoadFile(to_name);
            if (existing == content)
                return;
        }
    }

    std::cout << "Copy file " << to_name.generic_string() << std::endl;
    SaveFile(to_name, content);
}

static void CopyAndPrepareHtmlDirectory(const fs::path &from, const fs::path &to, Articles &articles,
                                        const std::string &rel_path = "../../") {
    // Если на месте целевой папки лежит файл или симлинк, то удаляем
    std::error_code ec;
    const auto status = fs::symlink_status(to, ec);
    if (!ec && !fs::is_directory(status))
        fs::remove(to);

    if (fs::create_directories(to))
        std::cout << "Make dir " << to.generic_string() << std::endl;

    for (const auto &entry : fs::directory_iterator(from)) {
        const fs::path &src_path = entry.path();
        const fs::path dst_path = to / src_path.filename();

        if (entry.is_directory())
            CopyAndPrepareHtmlDirectory(src_path, dst_path, articles, "../" + rel_path);
        else
            CopyAndPrepareHtmlFile(src_path, dst_path, rel_path, articles, src_path.filename() == "russian.html");
    }
}

void MakeCompsJsState::MakeLevel(uint32_t deep, const fs::path &upPath, const fs::path &relPath, bool photo_dir) {
    Articles articles;

    out += "items:{\n";

    for (const auto &entry : fs::directory_iterator(upPath)) {
        const fs::path &full_path = entry.path();
        const std::string name = full_path.filename().generic_string();
        const std::string extension = full_path.extension().generic_string();
        const fs::path target_path = relPath / name;

        // Ignore files
        if (deep == 0 && name == ".git")
            continue;
        if (extension == ".info")
            continue;

        // Make preview
        if (photo_dir && (extension == ".jpg" || extension == ".png")) {
            if (!fs::exists(target_path) || fs::last_write_time(target_path) < fs::last_write_time(full_path)) {
                if (!relPath.empty()) {
                    fs::create_directories(relPath);
                }
                const std::string command = "convert \"" + full_path.generic_string() +
                                            "\" -quality 85 -resize 300\\>x200\\> \"" + target_path.generic_string() +
                                            "\"";
                std::cout << command << std::endl;
                if (std::system(command.c_str()) != 0)
                    throw std::runtime_error("Failed to execute system(" + command + ")");
            }
        }

        out += QuoteJs(name);
        out += ":{";

        if (entry.is_directory()) {
            out += "\ndir:1,\n";
            MakeLevel(deep + 1, full_path, target_path, name == "photo");
            if (deep == 1 && extension == ".html")
                CopyAndPrepareHtmlDirectory(full_path, target_path, articles);
        } else {
            if (deep == 1 && extension == ".html") {
                CopyAndPrepareHtmlFile(full_path, target_path, "../", articles, true);
            } else if (deep == 1 && (name == "russian.txt" || name == "english.txt")) {
                std::string text = LoadFile(full_path);
                const auto a = text.find("\n\n");
                if (a == std::string::npos)
                    throw std::runtime_error("Incorrect file " + full_path.generic_string());
                const auto b = text.find("\n\n", a + 1);
                if (b == std::string::npos)
                    throw std::runtime_error("Incorrect file " + full_path.generic_string());

                out += "\nname:";
                const std::string comp_title = text.substr(0, a);
                if (!relPath.empty())
                    comp_names[comp_title] = relPath.generic_string();
                out += QuoteJs(comp_title);
                out += ",";
                out += "\nparams:";
                out += QuoteJs(text.substr(a + 2, b - a - 2));
                out += ",";
                out += "\nbody:";
                out += QuoteJs(text.substr(b + 2));
                out += ",";
            }

            // Push info file
            const fs::path info_file_path = full_path.generic_string() + ".info";
            if (fs::exists(info_file_path)) {
                std::string info_file = LoadFile(info_file_path);
                out += "\n";
                out += info_file;
                out += "\n";
            }
        }

        out += "},\n";
    }

    out += "},\n";

    if (relPath != "" && fs::exists(relPath)) {
        for (const auto &entry : fs::directory_iterator(relPath)) {
            const fs::path &dst_path = entry.path();
            if (!fs::exists(fs::symlink_status(upPath / dst_path.filename()))) {
                std::cout << "Remove " << dst_path.generic_string() << std::endl;
                fs::remove_all(dst_path);
            }
        }
    }

    if (!articles.empty()) {
        out += "synced:{\n";
        for (const auto &i : articles) {
            out += QuoteJs(i.first);
            out += ": ";
            out += QuoteJs(i.second);
            out += ",\n";
        }
        out += "},\n";
    }
}

int main() {
    try {
        MakeCompsJsState state;
        state.Start();
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Unknown error" << std::endl;
        return 1;
    }
}
