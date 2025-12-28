#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unistd.h>
#include <sys/utsname.h>
#include <ctime>

// ANSI color codes
#define COLOR_RESET   "\x1b[0m"
#define COLOR_RED     "\x1b[31m"
#define COLOR_GREEN   "\x1b[32m"
#define COLOR_YELLOW  "\x1b[33m"
#define COLOR_BLUE    "\x1b[34m"
#define COLOR_MAGENTA "\x1b[35m"
#define COLOR_CYAN    "\x1b[36m"
#define COLOR_WHITE   "\x1b[37m"

class Sfetch {
private:
    std::vector<std::string> logo_lines;
    std::vector<std::string> info_lines;
    
public:
    Sfetch() {
        logo_lines = {
            COLOR_CYAN "   /\\_/\\" COLOR_RESET,
            COLOR_CYAN "  ( o.o )" COLOR_RESET,
            COLOR_CYAN "   > ^ <" COLOR_RESET
        };
    }
    
    void getOSInfo() {
        std::ifstream os_release("/etc/os-release");
        std::string line;
        std::string name = "Linux";
        
        if (os_release.is_open()) {
            while (std::getline(os_release, line)) {
                if (line.find("PRETTY_NAME=") == 0) {
                    size_t start = line.find('"');
                    if (start != std::string::npos) {
                        size_t end = line.find('"', start + 1);
                        if (end != std::string::npos) {
                            name = line.substr(start + 1, end - start - 1);
                        }
                    }
                    break;
                } else if (line.find("NAME=") == 0 && name == "Linux") {
                    size_t start = line.find('"');
                    if (start != std::string::npos) {
                        size_t end = line.find('"', start + 1);
                        if (end != std::string::npos) {
                            name = line.substr(start + 1, end - start - 1);
                        }
                    }
                }
            }
            os_release.close();
        }
        
        struct utsname uname_data;
        if (uname(&uname_data) == 0) {
            info_lines.push_back(std::string(COLOR_GREEN "OS: " COLOR_RESET) + name);
            info_lines.push_back(std::string(COLOR_GREEN "Kernel: " COLOR_RESET) + std::string(uname_data.release));
        } else {
            info_lines.push_back(std::string(COLOR_GREEN "OS: " COLOR_RESET) + name);
            info_lines.push_back(std::string(COLOR_GREEN "Kernel: " COLOR_RESET) + "Unknown");
        }
    }
    
    void getUptime() {
        std::ifstream uptime_file("/proc/uptime");
        std::string line;
        
        if (uptime_file.is_open() && std::getline(uptime_file, line)) {
            std::istringstream iss(line);
            double seconds;
            iss >> seconds;
            
            int hours = static_cast<int>(seconds) / 3600;
            int minutes = (static_cast<int>(seconds) % 3600) / 60;
            
            std::ostringstream oss;
            oss << COLOR_GREEN "Uptime: " COLOR_RESET;
            if (hours > 0) {
                oss << hours << "h ";
            }
            oss << minutes << "m";
            
            info_lines.push_back(oss.str());
        } else {
            info_lines.push_back(COLOR_GREEN "Uptime: " COLOR_RESET "Unknown");
        }
    }
    
    void getCPUInfo() {
        std::ifstream cpuinfo("/proc/cpuinfo");
        std::string line;
        std::string model;
        
        if (cpuinfo.is_open()) {
            while (std::getline(cpuinfo, line)) {
                if (line.find("model name") != std::string::npos) {
                    size_t colon = line.find(':');
                    if (colon != std::string::npos) {
                        model = line.substr(colon + 2);
                        break;
                    }
                }
            }
            cpuinfo.close();
        }
        
        // Clean up CPU model string
        if (!model.empty()) {
            size_t start = model.find_first_not_of(" \t");
            if (start != std::string::npos) {
                model = model.substr(start);
            }
            
            info_lines.push_back(std::string(COLOR_GREEN "CPU: " COLOR_RESET) + model);
        } else {
            info_lines.push_back(COLOR_GREEN "CPU: " COLOR_RESET "Unknown");
        }
    }
    
    void getMemoryInfo() {
        std::ifstream meminfo("/proc/meminfo");
        std::string line;
        long mem_total = 0;
        long mem_available = 0;
        
        if (meminfo.is_open()) {
            while (std::getline(meminfo, line)) {
                if (line.find("MemTotal:") == 0) {
                    std::istringstream iss(line);
                    std::string label;
                    long value;
                    std::string unit;
                    iss >> label >> value >> unit;
                    mem_total = value;
                } else if (line.find("MemAvailable:") == 0) {
                    std::istringstream iss(line);
                    std::string label;
                    long value;
                    std::string unit;
                    iss >> label >> value >> unit;
                    mem_available = value;
                    break;
                }
            }
            meminfo.close();
        }
        
        if (mem_total > 0) {
            long mem_used = mem_total - mem_available;
            
            double total_gib = mem_total / 1048576.0;  // 1024 * 1024
            double used_gib = mem_used / 1048576.0;
            
            std::ostringstream oss;
            oss << COLOR_GREEN "Memory: " COLOR_RESET;
            oss.precision(1);
            oss << std::fixed << used_gib << "GiB / " << total_gib << "GiB";
            
            info_lines.push_back(oss.str());
        } else {
            info_lines.push_back(COLOR_GREEN "Memory: " COLOR_RESET "Unknown");
        }
    }
    
    void getShellInfo() {
        const char* shell = getenv("SHELL");
        const char* term = getenv("TERM");
        
        if (shell) {
            info_lines.push_back(std::string(COLOR_GREEN "Shell: " COLOR_RESET) + shell);
        } else {
            info_lines.push_back(COLOR_GREEN "Shell: " COLOR_RESET "Unknown");
        }
        
        if (term) {
            info_lines.push_back(std::string(COLOR_GREEN "Terminal: " COLOR_RESET) + term);
        } else {
            info_lines.push_back(COLOR_GREEN "Terminal: " COLOR_RESET "Unknown");
        }
    }
    
    void collectInfo() {
        info_lines.clear();
        getOSInfo();
        getUptime();
        getCPUInfo();
        getMemoryInfo();
        getShellInfo();
    }
    
    void display() {
        size_t logo_width = 0;
        for (const auto& line : logo_lines) {
            std::string clean_line;
            bool in_escape = false;
            for (char c : line) {
                if (c == '\x1b') in_escape = true;
                if (!in_escape) clean_line += c;
                if (c == 'm') in_escape = false;
            }
            if (clean_line.length() > logo_width) {
                logo_width = clean_line.length();
            }
        }
        
        logo_width += 4;
        
        size_t info_idx = 0;
        size_t info_count = info_lines.size();
        
        for (size_t i = 0; i < logo_lines.size(); i++) {
            std::cout << logo_lines[i];
            
            if (info_idx < info_count) {
                std::string clean_logo_line;
                bool in_escape = false;
                for (char c : logo_lines[i]) {
                    if (c == '\x1b') in_escape = true;
                    if (!in_escape) clean_logo_line += c;
                    if (c == 'm') in_escape = false;
                }
                
                size_t padding = logo_width - clean_logo_line.length();
                std::cout << std::string(padding, ' ') << info_lines[info_idx++];
            }
            
            std::cout << std::endl;
        }
        
      
        while (info_idx < info_count) {
            std::cout << std::string(logo_width, ' ') << info_lines[info_idx++] << std::endl;
        }
    }
};

int main() {
    Sfetch sfetch;
    sfetch.collectInfo();
    sfetch.display();
    return 0;
}