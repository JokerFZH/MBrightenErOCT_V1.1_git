#include "CollisionPressMon.h"
#include <sstream>
#include <vector>
#include <chrono>
#include <cstring>
#include "../Common/Pubh/tinyxml.h"

// Helper: 分割字符串
static std::vector<std::string> split(const std::string &s, char delim)
{
    std::vector<std::string> elems;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, delim))
        elems.push_back(item);
    return elems;
}

CollisionPressMon::CollisionPressMon()
{
    // 从 System.xml 读取压力传感器串口号，参考液体透镜的配置方式
    int comPort = 12; // 默认 COM12
    TiXmlDocument sysDoc;
    if (sysDoc.LoadFile("../conf/System.xml"))
    {
        TiXmlElement* pRoot = sysDoc.FirstChildElement("Config");
        if (pRoot)
        {
            TiXmlElement* pCom = pRoot->FirstChildElement("PressSensorComPort");
            if (pCom && pCom->GetText())
            {
                try {
                    comPort = std::stoi(pCom->GetText());
                }
                catch (...) {
                    // 保持默认值
                }
            }
        }
    }

    // 打开串口: 115200 8N1 NONE（parity=0 databit=8 stopbit=1）
    if (!open(comPort, 115200, 0, 8, 1))
    {
        throw std::runtime_error("CollisionPressMon: failed to open pressure sensor COM port");
    }

    m_running = true;
    m_thread = std::thread(&CollisionPressMon::RecvThread, this);
}

CollisionPressMon::~CollisionPressMon()
{
    m_running = false;
    if (m_thread.joinable())
        m_thread.join();
    close();
}

int CollisionPressMon::GetCH0Value()
{
    std::lock_guard<std::mutex> lk(m_valueMutex);
    return m_ch0Value;
}

int CollisionPressMon::GetCH1Value()
{
    std::lock_guard<std::mutex> lk(m_valueMutex);
    return m_ch1Value;
}

void CollisionPressMon::RecvThread()
{
    constexpr size_t BUF_SZ = 256;
    char buf[BUF_SZ];

    std::string partialLine; // 保存上一次残留

    while (m_running)
    {
        int n = receive(buf, BUF_SZ - 1);
        if (n <= 0)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }
        buf[n] = '\0';
        std::string incoming(buf);
        // 拼接残留数据
        incoming = partialLine + incoming;

        // 以换行切分
        auto lines = split(incoming, '\n');

        // 如果最后一个不是以\n结束，则保存为残留
        if (incoming.back() != '\n')
        {
            partialLine = lines.back();
            lines.pop_back();
        }
        else
        {
            partialLine.clear();
        }

        // 解析每一完整行
        for (auto &line : lines)
        {
            // 去掉可能的 \r
            if (!line.empty() && line.back() == '\r')
                line.pop_back();

            // 期待格式 CH0:4065\t3.275V
            if (line.rfind("CH0:", 0) == 0)
            {
                int val = std::stoi(line.substr(4));
                std::lock_guard<std::mutex> lk(m_valueMutex);
                m_ch0Value = val;
            }
            else if (line.rfind("CH1:", 0) == 0)
            {
                int val = std::stoi(line.substr(4));
                std::lock_guard<std::mutex> lk(m_valueMutex);
                m_ch1Value = val;
            }
        }
    }
}

