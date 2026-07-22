#include "readini.h"
#include <fstream>
using std::ifstream;
using std::ofstream;

bool ReadIni::Init(const std::string& filename)
{
	_lines.clear();
	_filename.clear();
	_fields.clear();

	std::string section;
	std::ifstream ifile(filename, std::ios::in);
	if (ifile.is_open())
	{
		_filename = filename;

		std::string str;
		std::string src;
		while (getline(ifile, str))
		{
			if (str.size() == 0) 
			{
				_lines.push_back({ LineType::Normal, str });
				continue;
			}

			// 去除windows风格回车字符
			if (str[str.size() - 1] == '\r') {
				str.pop_back();
			}

			// 保留源行
			src = str;

			// 去除左右空格
			Trim(str);

			// 注释
			if (str[0] == ';' || str[0] == '#') 
			{
				_lines.push_back({LineType::Explain, src});
				continue;
			}

			// 添加新域
			if (str.front() == '[' && str.back() == ']')
			{
				section.assign(str.begin() + 1, str.end() - 1);
				std::map<std::string, std::string> values;
				_fields.insert({ section, values });
				_lines.push_back({ LineType::Section, section });
			}
			else
			{
				// 添加域字段
				auto it = _fields.find(section);
				if (it != _fields.end())
				{
					std::pair<std::string, std::string> f;
					if (Split(str, f))
					{
						it->second.insert(f);
						_lines.push_back({ LineType::Field, f.first });
					}
					else {
						_lines.push_back({LineType::Normal, src});
					}
				}
				else {
					_lines.push_back({ LineType::Normal, src });
				}
			}

			str.clear();
		}
		return true;
	}

	return false;
}

std::string ReadIni::GetString(const std::string& section, const std::string& field, const std::string& def) const
{
	auto it = _fields.find(section);
	if (it != _fields.end())
	{
		auto it2 = it->second.find(field);
		if (it2 != it->second.end()) {
			std::string str = it2->second;
			Trim(str);
			return str;
		}
	}

	return def;
}

int ReadIni::GetInt(const std::string& section, const std::string& field, int def) const
{
	return std::stoi(GetString(section, field, std::to_string(def)));
}

double ReadIni::GetFloat(const std::string& section, const std::string& field, double def) const
{
	return std::stod(GetString(section, field, std::to_string(def)));
}

bool ReadIni::Split(const std::string& src, std::pair<std::string, std::string>& field) const
{
	auto pos = src.find_first_of('=');
	if (pos == std::string::npos) return false;

	field.first.assign(src.begin(), src.begin() + pos);
	field.second.assign(src.begin() + pos + 1, src.end());

	return true;
}

bool ReadIni::WriteFloat(const std::string& section, const std::string& field, double value)
{
	auto str = std::move(std::to_string(value));
	return WriteString(section, field, str);
}

bool ReadIni::WriteInt(const std::string& section, const std::string& field, int value)
{
	auto str = std::move(std::to_string(value));
	return WriteString(section, field, str);
}

bool ReadIni::WriteString(const std::string& section, const std::string& field, const std::string& value)
{
#ifdef _WIN32
	std::string lineFlag = "\r\n";
#else
	std::string lineFlag = "\n";
#endif
	if (section.empty() || field.empty()) return false;

	bool hasField = false;
	// 加入字段索引
	if (_fields.find(section) == _fields.end()) 
	{
		// 没有区段则添加至末尾
		_lines.push_back({ LineType::Section, section });
	}
	if (_fields[section].find(field) != _fields[section].end()) hasField = true;

	_fields[section][field] = value;

	ofstream ofile(_filename, std::ios::out | std::ios::in | std::ios::trunc);
	if (ofile.is_open())
	{
		std::string curSection;
		auto it = _lines.begin();
		while (it != _lines.end()) 
		{
			if (it->type == LineType::Section) 
			{
				// 该区段下无此字段,插入值在区段末尾中
				if (hasField == false && curSection == section) 
				{
					it = _lines.insert(it, {LineType::Field, field});
					ofile << field << "=" << value << lineFlag;
					++it;
				}
				curSection = it->line;
				ofile << '[' << it->line << "]" << lineFlag;
			}
			else if(it->type == LineType::Field) {
				ofile << it->line << "=" << _fields[curSection][it->line] << lineFlag;
			}
			else{
				ofile << it->line << lineFlag;
			}
			++it;
		}

		// 区段下无此字段
		if (hasField == false && curSection == section)
		{
			_lines.push_back({ LineType::Field, field });
			ofile << field << "=" << value << lineFlag;
		}

		return true;
	}

	return false;
}

void ReadIni::Trim(std::string& str) const
{
	std::string tmp;

	// 寻找第一个非空格位置
	auto it = str.begin();
	for (auto ch : str)
	{
		if (ch != ' ') break;
		++it;
	}

	// 寻找最后一个非空格位置
	auto e = str.end();
	size_t pos = str.find_last_not_of(' ');
	if (pos != std::string::npos) e = it + pos + 1;

	// 交换两个字符串
	tmp.assign(it, e);
	str.swap(tmp);
}
