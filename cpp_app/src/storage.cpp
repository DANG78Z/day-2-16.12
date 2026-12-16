#include "storage.hpp"

#include <filesystem>
#include <fstream>
#include <exception>
#include <sstream>
#include <utility>

#include "exceptions.hpp"
#include "validator.hpp"

namespace taskflow {
namespace {

std::string quote_field(const std::string& value) {
    if (value.find_first_of(";\"") == std::string::npos) {
        return value;
    }
    std::string escaped = "\"";
    for (const char ch : value) {
        if (ch == '"') {
            escaped += "\"\"";
        } else {
            escaped += ch;
        }
    }
    escaped += '"';
    return escaped;
}

std::vector<std::string> parse_csv_row(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool quoted = false;
    for (std::size_t index = 0; index < line.size(); ++index) {
        const char ch = line[index];
        if (quoted && ch == '"') {
            if (index + 1 < line.size() && line[index + 1] == '"') {
                field += '"';
                ++index;
            } else {
                quoted = false;
            }
        } else if (!quoted && ch == '"') {
            if (!field.empty()) {
                throw StorageError("Malformed quoted field in CSV data.");
            }
            quoted = true;
        } else if (!quoted && ch == ';') {
            fields.push_back(field);
            field.clear();
        } else {
            field += ch;
        }
    }
    if (quoted) {
        throw StorageError("Unterminated quoted field in CSV data.");
    }
    fields.push_back(field);
    return fields;
}

int parse_integer(const std::string& value, const std::string& field_name) {
    std::size_t parsed = 0;
    int number = 0;
    try {
        number = std::stoi(value, &parsed);
    } catch (const std::exception& error) {
        throw StorageError("Invalid " + field_name + " in CSV data: " + error.what());
    }
    if (parsed != value.size()) {
        throw StorageError("Invalid " + field_name + " in CSV data.");
    }
    return number;
}

}  // namespace

CsvStorage::CsvStorage(std::string filepath) : filepath_(std::move(filepath)) {}

bool CsvStorage::save_all(const std::vector<Task>& tasks) {
    try {
        const std::filesystem::path path(filepath_);
        if (path.has_parent_path()) {
            std::filesystem::create_directories(path.parent_path());
        }
        if (std::filesystem::exists(path)) {
            auto backup = path;
            backup.replace_extension(".bak");
            std::filesystem::copy_file(
                path, backup,
                std::filesystem::copy_options::overwrite_existing);
        }
        std::ofstream output(filepath_, std::ios::trunc);
        if (!output) {
            throw StorageError("Unable to open the task CSV file for writing: " + filepath_);
        }
        for (const auto& task : tasks) {
            std::ostringstream tags;
            for (std::size_t index = 0; index < task.tags.size(); ++index) {
                if (index != 0) {
                    tags << '|';
                }
                tags << task.tags[index];
            }
            output << task.id << ';' << quote_field(task.title) << ';'
                   << static_cast<int>(task.priority) << ';' << (task.is_done ? 1 : 0) << ';'
                   << quote_field(tags.str()) << '\n';
        }
        if (!output) {
            throw StorageError("Unable to write the task CSV file: " + filepath_);
        }
        return true;
    } catch (const StorageError&) {
        throw;
    } catch (const std::filesystem::filesystem_error& error) {
        throw StorageError(std::string("Task storage error: ") + error.what());
    }
}

std::vector<Task> CsvStorage::load_all() {
    const std::filesystem::path path(filepath_);
    if (!std::filesystem::exists(path)) {
        return {};
    }
    std::ifstream input(filepath_);
    if (!input) {
        throw StorageError("Unable to open the task CSV file for reading: " + filepath_);
    }

    std::vector<Task> tasks;
    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        if (line.empty()) {
            continue;
        }
        try {
            const auto fields = parse_csv_row(line);
            if (fields.size() != 5) {
                throw StorageError("Expected five fields in CSV data.");
            }
            const int id = parse_integer(fields[0], "task ID");
            const int priority = parse_integer(fields[2], "priority");
            const int is_done = parse_integer(fields[3], "completion flag");
            if (id <= 0 || priority < 1 || priority > 4 || (is_done != 0 && is_done != 1)) {
                throw StorageError("Task fields are outside their supported ranges.");
            }

            std::vector<std::string> tags;
            std::stringstream tag_stream(fields[4]);
            std::string tag;
            while (std::getline(tag_stream, tag, '|')) {
                if (!tag.empty()) {
                    tags.push_back(tag);
                }
            }
            const auto title = validate_task(fields[1], priority, tags);
            tasks.push_back(
                {id, title, static_cast<Priority>(priority), is_done == 1, std::move(tags)});
        } catch (const TaskFlowError& error) {
            throw StorageError("Invalid CSV line " + std::to_string(line_number) + ": " +
                               error.what());
        }
    }
    if (!input.eof()) {
        throw StorageError("Error reading the task CSV file: " + filepath_);
    }
    return tasks;
}

}  // namespace taskflow
