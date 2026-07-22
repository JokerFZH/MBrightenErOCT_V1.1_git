#pragma once


using namespace System;
using namespace System::ComponentModel;
using namespace System::Collections;
using namespace System::Xml;
using namespace System::Net::Sockets;
using namespace System::Net;
using namespace System::Diagnostics;
using namespace Microsoft::Win32;


ref class AutoStart
{
public:
	/// <summary>
		/// 将本程序设为开启自启
		/// </summary>
		/// <param name="onOff">自启开关</param>
		/// <returns></returns>
	 static bool SetMeStart(bool onOff)
	{
		bool isOk = false;
		String ^appName = Process::GetCurrentProcess()->MainModule->ModuleName;
		String ^appPath = Process::GetCurrentProcess()->MainModule->FileName;
		isOk = SetAutoStart(onOff, appName, appPath);
		return isOk;
	}

	/// <summary>
	/// 将应用程序设为或不设为开机启动
	/// </summary>
	/// <param name="onOff">自启开关</param>
	/// <param name="appName">应用程序名</param>
	/// <param name="appPath">应用程序完全路径</param>
	static bool SetAutoStart(bool onOff, String ^appName, String ^appPath)
	{
		bool isOk = true;
		//如果从没有设为开机启动设置到要设为开机启动
		if (!IsExistKey(appName) && onOff)
		{
			isOk = SelfRunning(onOff, appName, appPath);
		}
		//如果从设为开机启动设置到不要设为开机启动
		else if (IsExistKey(appName) && !onOff)
		{
			isOk = SelfRunning(onOff, appName, appPath);
		}
		return isOk;
	}

	/// <summary>
	/// 判断注册键值对是否存在，即是否处于开机启动状态
	/// </summary>
	/// <param name="keyName">键值名</param>
	/// <returns></returns>
	static bool IsExistKey(String ^keyName)
	{
		try
		{
			bool _exist = false;
			RegistryKey ^local = Registry::LocalMachine;
			RegistryKey ^runs = local->OpenSubKey("SOFTWARE/Microsoft/Windows/CurrentVersion/Run", true);
				if (runs == nullptr)
				{
					RegistryKey ^key2 = local->CreateSubKey("SOFTWARE");
					RegistryKey ^key3 = key2->CreateSubKey("Microsoft");
					RegistryKey ^key4 = key3->CreateSubKey("Windows");
					RegistryKey ^key5 = key4->CreateSubKey("CurrentVersion");
					RegistryKey ^key6 = key5->CreateSubKey("Run");
					runs = key6;
				}
			array<String^> ^ runsName = runs->GetValueNames();
			for each(String ^strName in runsName)
			{
				if (strName->ToUpper() == keyName->ToUpper())
				{
					_exist = true;
					return _exist;
				}
			}
			return _exist;

		}
		catch(Exception ^ex)
		{
			return false;
		}
	}

	/// <summary>
	/// 写入或删除注册表键值对,即设为开机启动或开机不启动
	/// </summary>
	/// <param name="isStart">是否开机启动</param>
	/// <param name="exeName">应用程序名</param>
	/// <param name="path">应用程序路径带程序名</param>
	/// <returns></returns>
	static bool SelfRunning(bool isStart, String ^exeName, String ^path)
	{
		try
		{
			RegistryKey ^local = Registry::LocalMachine;
			RegistryKey ^key = local->OpenSubKey("SOFTWARE/Microsoft/Windows/CurrentVersion/Run", true);
				if (key == nullptr)
				{
					local->CreateSubKey("SOFTWARE/Microsoft/Windows/CurrentVersion/Run");
				}
			//若开机自启动则添加键值对
			if (isStart)
			{
				key->SetValue(exeName, path);
				key->Close();
			}
			else//否则删除键值对
			{
				//String[] keyNames = key.GetValueNames();
				//foreach(String keyName in keyNames)
				//{
				//	if (keyName.ToUpper() == exeName.ToUpper())
				//	{
				//		key.DeleteValue(exeName);
				//		key.Close();
				//	}
				//}
			}
		}
		catch (Exception ^ex)
		{
			//String ss = ex->Message;
			return false;
			//throw;
		}

		return true;
	}
};

