#ifndef __READINI_H__
#define __READINI_H__
#include <map>
#include <string>
#include <utility>
#include <vector>
#include <stdexcept>

#ifdef UTIL_EXPORTS
#define __ReadIni__APIDLL __declspec(dllexport) 
#else
#define __ReadIni__APIDLL __declspec(dllimport) 
#endif


/************************************************************
  * @brief 简单的读写ini文件功能类
  * @file readini.h
  * @author weiqi.li
  * @date 2019-02-27
************************************************************/
class  ReadIni
{
public:
	__ReadIni__APIDLL ReadIni() = default;

	__ReadIni__APIDLL ReadIni(const std::string& filename) {
		if (!Init(filename)) throw std::runtime_error("Init file failed");
	}

	//! 初始化一个filename文件,成功返回true,失败返回false
	__ReadIni__APIDLL bool Init(const std::string& filename);

	/**
		* @name 读取一个区域中的字段名-值
		* @{
		* @param section 域名称
		* @param field 字段名
		* @param def 默认值
		* @return 返回一个值
		*/
	__ReadIni__APIDLL std::string GetString(const std::string& section, const std::string& field, const std::string& def) const;
	__ReadIni__APIDLL int GetInt(const std::string& section, const std::string& field, int def) const;
	__ReadIni__APIDLL double GetFloat(const std::string& section, const std::string& field, double def) const;
	/** @} */

	/**
		* @name 改写一个区域中字段的值
		* @{
		* @param section 域名称
		* @param field 字段名
		* @param value 字段值
		* @return 成功返回true,失败返回false
		*/
	__ReadIni__APIDLL bool WriteString(const std::string& section, const std::string& field, const std::string& value);
	__ReadIni__APIDLL bool WriteFloat(const std::string& section, const std::string& field, double value);
	__ReadIni__APIDLL bool WriteInt(const std::string& section, const std::string& field, int value);
	/** @} */
protected:
	//! 去除左右空格
	void Trim(std::string& str) const;
	//! 分割字符串
	bool Split(const std::string& src, std::pair<std::string, std::string>& field) const;
private:
	/**
		* @brief 行类型 分为普通行,区段,字段,注释
		*/
	enum class LineType
	{
		Normal,
		Section,
		Field,
		Explain
	};

	/**
		* @brief 行信息
		*/
	struct LineInfo
	{
		LineType type;
		std::string line;
	};

	//! 字段索引
	std::map<std::string, std::map<std::string, std::string>> _fields;
	//! 行内容
	std::vector<LineInfo> _lines;
	//! 文件名称
	std::string _filename;
};
#endif // __READINI_H__