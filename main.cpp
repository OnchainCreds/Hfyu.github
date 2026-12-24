#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

enum class Priority { Low, Medium, High };

std::optional<Priority> priorityFromString(const std::string& s) {
    if (s == "low") return Priority::Low;
    if (s == "medium") return Priority::Medium;
    if (s == "high") return Priority::High;
    return std::nullopt;
}

std::string priorityToString(Priority p) {
    switch (p) {
        case Priority::Low: return "low";
        case Priority::Medium: return "medium";
        case Priority::High: return "high";
    }
    return "low";
}

int priorityRank(Priority p) {
    switch (p) {
        case Priority::Low: return 1;
        case Priority::Medium: return 2;
        case Priority::High: return 3;
    }
    return 0;
}

std::string escapeField(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '|') out += "\\|";
        else out += c;
    }
    return out;
}

std::string unescapeField(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size() && s[i + 1] == '|') {
            out += '|';
            ++i;
        } else {
            out += s[i];
        }
    }
    return out;
}

struct Task {
    unsigned int id;
    std::string title;
    std::string description;
    Priority priority;
    bool completed = false;

    std::string serialize() const {
        std::ostringstream oss;
        oss << id << "|"
            << escapeField(title) << "|"
            << escapeField(description) << "|"
            << priorityToString(priority) << "|"
            << (completed ? "true" : "false");
        return oss.str();
    }

    static std::optional<Task> deserialize(const std::string& line) {
        std::vector<std::string> parts;
        std::string current;
        bool escape = false;
        for (char c : line) {
            if (escape) {
                current += c;
                escape = false;
            } else if (c == '\\') {
                current += c;
                escape = true;
            } else if (c == '|') {
                parts.push_back(current);
                current.clear();
            } else {
                current += c;
            }
        }
        parts.push_back(current);

        if (parts.size() != 5) return std::nullopt;
        try {
            Task t;
            t.id = std::stoul(parts[0]);
            t.title = unescapeField(parts[1]);
            t.description = unescapeField(parts[2]);
            auto p = priorityFromString(parts[3]);
            if (!p) return std::nullopt;
            t.priority = *p;
            t.completed = (parts[4] == "true");
            return t;
        } catch (...) {
            return std::nullopt;
        }
    }
};

class TaskManager {
public:
    unsigned int addTask(const std::string& title,
                         const std::string& desc,
                         Priority priority) {
        unsigned int id = nextId_++;
        tasks_[id] = Task{id, title, desc, priority, false};
        return id;
    }

    bool completeTask(unsigned int id) {
        auto it = tasks_.find(id);
        if (it == tasks_.end()) return false;
        it->second.completed = true;
        return true;
    }

    bool removeTask(unsigned int id) {
        return tasks_.erase(id) > 0;
    }

    std::vector<Task> listTasks(std::optional<Priority> filter) const {
        std::vector<Task> result;
        for (const auto& [id, t] : tasks_) {
            if (!filter || t.priority == *filter) result.push_back(t);
        }
        std::sort(result.begin(), result.end(),
                  [](const Task& a, const Task& b) {
                      int ra = priorityRank(a.priority);
                      int rb = priorityRank(b.priority);
                      if (ra != rb) return ra > rb;
                      return a.id < b.id;
                  });
        return result;
    }

    bool save(const std::string& path) const {
        std::ofstream out(path);
        if (!out) return false;
        out << nextId_ << "\n";
        for (const auto& [id, t] : tasks_) {
            out << t.serialize() << "\n";
        }
        return out.good();
    }

    static TaskManager load(const std::string& path) {
        TaskManager manager;
        std::ifstream in(path);
        if (!in) return manager;

        std::string line;
        if (std::getline(in, line)) {
            try { manager.nextId_ = std::stoul(line); }
            catch (...) { manager.nextId_ = 1; }
        }
        while (std::getline(in, line)) {
            auto t = Task::deserialize(line);
            if (t) manager.tasks_[t->id] = *t;
        }
        return manager;
    }

private:
    std::map<unsigned int, Task> tasks_;
    unsigned int nextId_ = 1;
};

std::vector<std::string> splitArgs(const std::string& line) {
    std::istringstream iss(line);
    std::vector<std::string> args;
    std::string token;
    while (iss >> token) args.push_back(token);
    return args;
}

int main() {
    const std::string path = "tasks.db";
    TaskManager manager = TaskManager::load(path);

    std::cout << "Simple Task Manager (C++)\n";
    std::cout << "Commands: add <title> <desc> <low|medium|high>, list [priority],\n";
    std::cout << "          complete <id>, remove <id>, save, quit\n";

    std::string line;
    while (true) {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line)) break;
        auto args = splitArgs(line);
        if (args.empty()) continue;

        const std::string& cmd = args[0];

        if (cmd == "add") {
            if (args.size() < 4) {
                std::cout << "Usage: add <title> <desc> <priority>\n";
                continue;
            }
            auto p = priorityFromString(args[3]);
            if (!p) {
                std::cout << "Invalid priority\n";
                continue;
            }
            unsigned int id = manager.addTask(args[1], args[2], *p);
            std::cout << "Added task #" << id << "\n";
        } else if (cmd == "list") {
            std::optional<Priority> filter;
            if (args.size() >= 2) filter = priorityFromString(args[1]);
            auto tasks = manager.listTasks(filter);
            if (tasks.empty()) {
                std::cout << "No tasks.\n";
            } else {
                for (const auto& t : tasks) {
                    std::cout << (t.completed ? "[x] " : "[ ] ")
                              << "#" << t.id << " ["
                              << priorityToString(t.priority) << "] "
                              << t.title << " - " << t.description << "\n";
                }
            }
        } else if (cmd == "complete") {
            if (args.size() >= 2) {
                try {
                    unsigned int id = std::stoul(args[1]);
                    std::cout << (manager.completeTask(id)
                                      ? "Completed task #"
                                      : "Task not found #")
                              << id << "\n";
                } catch (...) {
                    std::cout << "Invalid id\n";
                }
            }
        } else if (cmd == "remove") {
            if (args.size() >= 2) {
                try {
                    unsigned int id = std::stoul(args[1]);
                    std::cout << (manager.removeTask(id)
                                      ? "Removed task #"
                                      : "Task not found #")
                              << id << "\n";
                } catch (...) {
                    std::cout << "Invalid id\n";
                }
            }
        } else if (cmd == "save") {
            std::cout << (manager.save(path) ? "Saved\n" : "Save failed\n");
        } else if (cmd == "quit") {
            manager.save(path);
            std::cout << "Goodbye!\n";
            break;
        } else {
            std::cout << "Unknown command\n";
        }
    }
    return 0;
}