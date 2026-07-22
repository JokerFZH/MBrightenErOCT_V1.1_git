#include "CollisionCapMon.h"
#include "../Common/Pubh/tinyxml.h"
#include <sstream>
#include <chrono>
#include <vector>

static std::vector<std::string> split(const std::string& s, char delim)
{
    std::vector<std::string> res;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, delim))
        res.push_back(item);
    return res;
}

CollisionCapMon::CollisionCapMon()
{
    int comPort = 13; // 默认 COM13
    TiXmlDocument doc;
    if (doc.LoadFile("../conf/System.xml"))
    {
        if (auto* root = doc.FirstChildElement("Config"))
        {
            if (auto* node = root->FirstChildElement("CapSensorComPort"))
            {
                if (node->GetText())
                {
                    try { comPort = std::stoi(node->GetText()); } catch (...) {}
                }
            }
        }
    }

    if (!open(comPort, 115200, 0, 8, 1))
        throw std::runtime_error("CollisionCapMon: open COM failed");

    m_running = true;
    m_thread = std::thread(&CollisionCapMon::RecvThread, this);
}

CollisionCapMon::~CollisionCapMon()
{
    m_running = false;
    if (m_thread.joinable()) m_thread.join();
    close();
}

int CollisionCapMon::GetValue()
{
    std::lock_guard<std::mutex> lk(m_valueMutex);
    return m_value;
}

void CollisionCapMon::RecvThread()
{
    constexpr size_t BUF_SZ = 256;
    char buf[BUF_SZ];
    std::string partial;

    while (m_running)
    {
        int n = receive(buf, BUF_SZ - 1);
        if (n <= 0) { std::this_thread::sleep_for(std::chrono::milliseconds(10)); continue; }
        buf[n] = '\0';
        std::string data = partial + std::string(buf);

        auto lines = split(data, '\n');
        if (data.back() != '\n') { partial = lines.back(); lines.pop_back(); } else partial.clear();

        for (auto& l : lines)
        {
            if (!l.empty() && l.back() == '\r') l.pop_back();
            // 先过滤错误报文
            if (l.rfind("###", 0) == 0) continue;

            // 期望格式示例：" MC1081单端: D2 19807 F2 6.204 MHz"
            if (l.find("MC1081") != std::string::npos)
            {
                // 按空格拆分
                auto parts = split(l, ' ');
                for (const auto &tok : parts)
                {
                    // 找到第一个全部为数字的 token
                    if (!tok.empty() && std::all_of(tok.begin(), tok.end(), ::isdigit))
                    {
                        int v = std::stoi(tok);
                        std::lock_guard<std::mutex> lk(m_valueMutex);
                        m_value = v;
                        break;
                    }
                }
            }
        }
    }
}
