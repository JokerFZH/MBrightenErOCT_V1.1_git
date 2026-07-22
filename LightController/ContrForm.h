#pragma once
#include "serialport_util.h"
#include "AutoStart.h"


#include <VCSELControlAPI.h>
//#include <iostream>
//#include <iomanip>
//#include <string>
//#include <VCSELControlAPI.h>
//#include <windows.h>
//#include <vector>
//#include <EnumConversions.h>

namespace LightController {

	using namespace System;
	using namespace System::ComponentModel;
	using namespace System::Collections;
	using namespace System::Windows::Forms;
	using namespace System::Data;
	using namespace System::Drawing;
	using namespace SerialPortWrapper;
	using namespace System::Xml;
	using namespace System::Net::Sockets;
	using namespace System::Net;
	/// <summary>
	/// ContrForm 摘要
	/// </summary>
	public ref class ContrForm : public System::Windows::Forms::Form
	{
	public:
		static ContrForm ^g_this;
		ContrForm(void)
		{
			m_dev = NULL;
			g_this = this;
			InitializeComponent();
			//
			//TODO:  在此处添加构造函数代码
			//

			//this->WindowState = FormWindowState::Minimized;
			comBoxSer->DataSource = System::IO::Ports::SerialPort::GetPortNames();
			Init();
			//this->showTaskBar->Visible = false; //使Form不在任务栏上显示

			this->Hide();
			//AutoStart::SetMeStart(true);
		}

	protected:
		/// <summary>
		/// 清理所有正在使用的资源。
		/// </summary>
		~ContrForm()
		{
			if (components)
			{
				delete components;
			}
			if (m_dev != NULL)
			{
				laserOff(m_dev);
				closeDevice(m_dev);
			}
		}
	private: System::Windows::Forms::NotifyIcon^  showTaskBar;
	private: System::IO::Ports::SerialPort^  serialPort1;
	private: System::Windows::Forms::ComboBox^  comBoxSer;
	private: System::Windows::Forms::Label^  label122;


	private: System::Windows::Forms::Button^  btOpen;
	private: System::Windows::Forms::Button^  btClose;
	private: System::Windows::Forms::Button^  btSave;
	private: System::Windows::Forms::Label^  label2;
	private: System::Windows::Forms::TextBox^  txtBoxIPPort;

	private: System::Windows::Forms::GroupBox^  groupBox1;
	private: System::Windows::Forms::Label^  label3;
	private: System::Windows::Forms::Timer^  timer30s;

	protected:

	protected:
	private: System::ComponentModel::IContainer^  components;

	private:
		/// <summary>
		/// 必需的设计器变量。
		/// </summary>
		VCSELControlHandle m_dev;
	private: System::Windows::Forms::CheckBox^ ckDisableCloseFunc;

		   int   deviceCount;
#pragma region Windows Form Designer generated code
		/// <summary>
		/// 设计器支持所需的方法 - 不要修改
		/// 使用代码编辑器修改此方法的内容。
		/// </summary>
		void InitializeComponent(void)
		{
			this->components = (gcnew System::ComponentModel::Container());
			System::ComponentModel::ComponentResourceManager^ resources = (gcnew System::ComponentModel::ComponentResourceManager(ContrForm::typeid));
			this->showTaskBar = (gcnew System::Windows::Forms::NotifyIcon(this->components));
			this->serialPort1 = (gcnew System::IO::Ports::SerialPort(this->components));
			this->comBoxSer = (gcnew System::Windows::Forms::ComboBox());
			this->label122 = (gcnew System::Windows::Forms::Label());
			this->btOpen = (gcnew System::Windows::Forms::Button());
			this->btClose = (gcnew System::Windows::Forms::Button());
			this->btSave = (gcnew System::Windows::Forms::Button());
			this->label2 = (gcnew System::Windows::Forms::Label());
			this->txtBoxIPPort = (gcnew System::Windows::Forms::TextBox());
			this->groupBox1 = (gcnew System::Windows::Forms::GroupBox());
			this->ckDisableCloseFunc = (gcnew System::Windows::Forms::CheckBox());
			this->label3 = (gcnew System::Windows::Forms::Label());
			this->timer30s = (gcnew System::Windows::Forms::Timer(this->components));
			this->groupBox1->SuspendLayout();
			this->SuspendLayout();
			// 
			// showTaskBar
			// 
			this->showTaskBar->Icon = (cli::safe_cast<System::Drawing::Icon^>(resources->GetObject(L"showTaskBar.Icon")));
			this->showTaskBar->Text = L"LightController";
			this->showTaskBar->Visible = true;
			this->showTaskBar->MouseDoubleClick += gcnew System::Windows::Forms::MouseEventHandler(this, &ContrForm::showTaskBar_MouseDoubleClick);
			// 
			// comBoxSer
			// 
			this->comBoxSer->Enabled = false;
			this->comBoxSer->Font = (gcnew System::Drawing::Font(L"宋体", 12, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(134)));
			this->comBoxSer->FormattingEnabled = true;
			this->comBoxSer->Location = System::Drawing::Point(142, 19);
			this->comBoxSer->Name = L"comBoxSer";
			this->comBoxSer->Size = System::Drawing::Size(100, 24);
			this->comBoxSer->TabIndex = 0;
			// 
			// label122
			// 
			this->label122->AutoSize = true;
			this->label122->Font = (gcnew System::Drawing::Font(L"宋体", 12, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(134)));
			this->label122->Location = System::Drawing::Point(4, 22);
			this->label122->Name = L"label122";
			this->label122->Size = System::Drawing::Size(135, 16);
			this->label122->TabIndex = 1;
			this->label122->Text = L"Com port(57600):";
			// 
			// btOpen
			// 
			this->btOpen->Location = System::Drawing::Point(119, 163);
			this->btOpen->Name = L"btOpen";
			this->btOpen->Size = System::Drawing::Size(72, 33);
			this->btOpen->TabIndex = 3;
			this->btOpen->Text = L"Open";
			this->btOpen->UseVisualStyleBackColor = true;
			this->btOpen->Click += gcnew System::EventHandler(this, &ContrForm::btOpen_Click);
			// 
			// btClose
			// 
			this->btClose->Location = System::Drawing::Point(200, 163);
			this->btClose->Name = L"btClose";
			this->btClose->Size = System::Drawing::Size(72, 33);
			this->btClose->TabIndex = 4;
			this->btClose->Text = L"Close";
			this->btClose->UseVisualStyleBackColor = true;
			this->btClose->Click += gcnew System::EventHandler(this, &ContrForm::btClose_Click);
			// 
			// btSave
			// 
			this->btSave->Location = System::Drawing::Point(164, 95);
			this->btSave->Name = L"btSave";
			this->btSave->Size = System::Drawing::Size(78, 33);
			this->btSave->TabIndex = 5;
			this->btSave->Text = L"Save";
			this->btSave->UseVisualStyleBackColor = true;
			this->btSave->Click += gcnew System::EventHandler(this, &ContrForm::btSave_Click);
			// 
			// label2
			// 
			this->label2->AutoSize = true;
			this->label2->Font = (gcnew System::Drawing::Font(L"宋体", 12, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(134)));
			this->label2->Location = System::Drawing::Point(32, 57);
			this->label2->Name = L"label2";
			this->label2->Size = System::Drawing::Size(103, 16);
			this->label2->TabIndex = 6;
			this->label2->Text = L"Server port:";
			// 
			// txtBoxIPPort
			// 
			this->txtBoxIPPort->Font = (gcnew System::Drawing::Font(L"宋体", 12, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(134)));
			this->txtBoxIPPort->Location = System::Drawing::Point(142, 52);
			this->txtBoxIPPort->Name = L"txtBoxIPPort";
			this->txtBoxIPPort->Size = System::Drawing::Size(100, 26);
			this->txtBoxIPPort->TabIndex = 7;
			this->txtBoxIPPort->Text = L"7896";
			// 
			// groupBox1
			// 
			this->groupBox1->Controls->Add(this->ckDisableCloseFunc);
			this->groupBox1->Controls->Add(this->comBoxSer);
			this->groupBox1->Controls->Add(this->btSave);
			this->groupBox1->Controls->Add(this->txtBoxIPPort);
			this->groupBox1->Controls->Add(this->label122);
			this->groupBox1->Controls->Add(this->label2);
			this->groupBox1->Location = System::Drawing::Point(12, 12);
			this->groupBox1->Name = L"groupBox1";
			this->groupBox1->Size = System::Drawing::Size(260, 134);
			this->groupBox1->TabIndex = 8;
			this->groupBox1->TabStop = false;
			this->groupBox1->Text = L"Config";
			// 
			// ckDisableCloseFunc
			// 
			this->ckDisableCloseFunc->AutoSize = true;
			this->ckDisableCloseFunc->Location = System::Drawing::Point(15, 95);
			this->ckDisableCloseFunc->Name = L"ckIsAuto";
			this->ckDisableCloseFunc->Size = System::Drawing::Size(138, 16);
			this->ckDisableCloseFunc->TabIndex = 8;
			this->ckDisableCloseFunc->Text = L"Disable close func.";
			this->ckDisableCloseFunc->UseVisualStyleBackColor = true;
			// 
			// label3
			// 
			this->label3->AutoSize = true;
			this->label3->Font = (gcnew System::Drawing::Font(L"宋体", 12, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(134)));
			this->label3->Location = System::Drawing::Point(24, 171);
			this->label3->Name = L"label3";
			this->label3->Size = System::Drawing::Size(87, 16);
			this->label3->TabIndex = 9;
			this->label3->Text = L"Light set:";
			// 
			// timer30s
			// 
			this->timer30s->Enabled = true;
			this->timer30s->Interval = 30000;
			this->timer30s->Tick += gcnew System::EventHandler(this, &ContrForm::timer30s_Tick);
			// 
			// ContrForm
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(6, 12);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->AutoSize = true;
			this->ClientSize = System::Drawing::Size(283, 217);
			this->Controls->Add(this->label3);
			this->Controls->Add(this->groupBox1);
			this->Controls->Add(this->btClose);
			this->Controls->Add(this->btOpen);
			this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedSingle;
			this->Icon = (cli::safe_cast<System::Drawing::Icon^>(resources->GetObject(L"$this.Icon")));
			this->MaximizeBox = false;
			this->Name = L"ContrForm";
			this->StartPosition = System::Windows::Forms::FormStartPosition::CenterParent;
			this->Text = L"Light Controller";
			this->WindowState = System::Windows::Forms::FormWindowState::Minimized;
			this->FormClosing += gcnew System::Windows::Forms::FormClosingEventHandler(this, &ContrForm::ContrForm_FormClosing);
			this->SizeChanged += gcnew System::EventHandler(this, &ContrForm::ContrForm_SizeChanged);
			this->groupBox1->ResumeLayout(false);
			this->groupBox1->PerformLayout();
			this->ResumeLayout(false);
			this->PerformLayout();

		}
#pragma endregion
	private: System::Void showTaskBar_MouseDoubleClick(System::Object^  sender, System::Windows::Forms::MouseEventArgs^  e) {
		if (e->Button == System::Windows::Forms::MouseButtons::Left)//判断鼠标的按键
		{
			//点击时判断form是否显示,显示就隐藏,隐藏就显示
			if (this->WindowState == FormWindowState::Normal)
			{
				this->WindowState = FormWindowState::Minimized;
				this->Hide();
			}
			else if (this->WindowState == FormWindowState::Minimized)
			{
				this->Show();
				this->WindowState = FormWindowState::Normal;
				this->Activate();
			}
		}
		//else if (e->Button == System::Windows::Forms::MouseButtons::Right)
		//{
		//	//右键退出事件
		//	if (MessageBox::Show("是否需要关闭程序？", "提示:", MessageBoxButtons::OKCancel, MessageBoxIcon::Exclamation) == System::Windows::Forms::DialogResult::OK)//出错提示
		//	{
		//		//关闭窗口
		//		DialogResult = System::Windows::Forms::DialogResult::No;
		//		//Dispose();
		//		Close();
		//	}
		//}
	}
	private: System::Void ContrForm_SizeChanged(System::Object^  sender, System::EventArgs^  e) {


		if (this->WindowState == FormWindowState::Normal)
		{
			this->showTaskBar->Visible = true; //托盘图标隐藏
		}
		if (this->WindowState == FormWindowState::Minimized)//最小化事件
		{
			this->Hide();//最小化时窗体隐藏
		}
	}

	private:

		static String^ GetSystemCfg(String ^type)
		{
			String ^defaultData = "COM4";
			XmlReader ^reader = gcnew XmlTextReader("../Conf/System.xml");
			XmlDocument ^doc = gcnew XmlDocument();
			doc->Load(reader);
			XmlNode^ root = doc->DocumentElement;
			//选取DefaultLangugae节点 
			XmlNode ^node = root->SelectSingleNode(type);
			if (node != nullptr)
			{
				//取出节点中的内容 
				defaultData = node->InnerText;
			}
			reader->Close();
			//reader->Dispose();
			return defaultData;
		}

		static void SetDefaultLanguage(String  ^type, String ^data)
		{

			XmlDocument ^doc = gcnew XmlDocument();
			doc->Load(".. /Conf/System.xml");
			XmlNode ^xnuser = doc->DocumentElement->SelectSingleNode(type);
			if (xnuser != nullptr)
			{
				xnuser->InnerText = data;
			}
			doc->Save(".. /Conf/System.xml");
		}
#pragma region socket
	private:
		//SerialPortConn ^m_SerialPortConn;
		void Init()
		{
			try
			{
				//启动socket 服务
				txtBoxIPPort->Text = GetSystemCfg("CtrIPPort");
				SocketServie();

				InitLight();
				////m_SerialPortConn = gcnew SerialPortConn();
				//serialPort1->PortName = GetDefaultLanguage("ComPort");
				////serialPort1->BaudRate = Convert::ToInt32(GetDefaultLanguage("CtrIPPort"));
				//serialPort1->StopBits = StopBits::One;
				//serialPort1->Parity = Parity::None;
				//serialPort1->ReadTimeout = 1500;
				//serialPort1->WriteTimeout = 1500;
				//comBoxSer->SelectedItem = serialPort1->PortName; //System::IO::Ports::SerialPort::GetPortNames()->FindIndex(serialPort1->PortName);
				//comBoxSer->Invalidate();

				//ConnectSerialPort();



				//if (hasPanel)
				//{
	
				//	VCSELPanelStatus status = getPanelStatus(m_dev);
				//	VCSELLaserStatus status1 = getLaserStatus(m_dev);

				//	laserOn(m_dev);
				//	status1 = getLaserStatus(m_dev);
				//	status = getPanelStatus(m_dev);
				//	//laserOff(dev);
				//}
				//else
				//{

				//}


			}
			catch (Exception ^ex)
			{
				MessageBox::Show("Warning:" + ex->Message, "Warning", MessageBoxButtons::OK, MessageBoxIcon::Warning);
			}
		}

		bool  InitLight()
		{
			deviceCount = scanForDevices();
			if (deviceCount != 1)
			{
				return false;
			}

			const int bufferSize = 512;
			int len = bufferSize;

			char laser_serial[bufferSize];
			char laser_port[bufferSize];
			char panel_serial[bufferSize];
			char panel_port[bufferSize];

			int hasPanel;

			getDeviceByIndex(0, laser_serial, laser_port, panel_serial, panel_port, &hasPanel, bufferSize);

			m_dev = initDeviceByIndex(0);

			return true;
		}

		String ^ getErrorStr()
		{
			if (isError())
			{
				char buffer[512];
				getError(buffer, 512);
				return gcnew String(buffer);
			}

			return nullptr;
		}

		bool  ConnectSerialPort()
		{
			bool re = false;
			try
			{
				//serialPort1->PortName = comBoxSer->SelectedItem->ToString();
				//re = m_SerialPortConn->initSerialPort(serialPort1, serialPort1->PortName, 57600);
			}
			catch (Exception ^ ex)
			{

			}
			return re;

		}
		void  DisConnect()
		{
			//if (m_SerialPortConn != nullptr)
			//{
			//	m_SerialPortConn->closeSerialPort(serialPort1);
			//}
		}

	public:

		delegate void UpdateOpenOrCloseUIDelegate(bool isOpen);
		void OpenOrCloseUI(bool isOpen)
		{
			if (isOpen)
			{
				btClose->Enabled = true;
				btOpen->Enabled = false;
			}
			else
			{
				btClose->Enabled = false;
				btOpen->Enabled = true;
			}

			this->btOpen->Invalidate();
			this->btClose->Invalidate();
		}
		bool OpenOrClose(bool isOpen)
		{
			if (ckDisableCloseFunc->Checked)
			{
				return true;
			}
			if (deviceCount == 0 && m_dev == 0)
			{
				if (!InitLight())
				{
					return false;
				}
			}

			if (isOpen)
			{
				laserOn(m_dev);
			}
			else
			{
				laserOff(m_dev);
			}

			UpdateOpenOrCloseUIDelegate^ mi = gcnew UpdateOpenOrCloseUIDelegate(this, &ContrForm::OpenOrCloseUI);
			this->BeginInvoke(mi, isOpen);

	
			return true;
		}



		static Socket ^socket = gcnew Socket(AddressFamily::InterNetwork, SocketType::Stream, ProtocolType::Tcp);
		static array<Byte> ^result = gcnew array<Byte>(1024);

		void SocketServie()
		{
			//Console.WriteLine("服务端已启动");
			//String ^host = INADDR_ANY;//IP地址
			int port = Convert::ToInt32(GetSystemCfg("CtrIPPort"));;//端口
			socket->Bind(gcnew System::Net::IPEndPoint(IPAddress::Any, port));
			socket->Listen(100);//设定最多100个排队连接请求

			Thread ^myThread = gcnew Thread(gcnew ThreadStart(&ContrForm::ListenClientConnect));//通过多线程监听客户端连接  
			myThread->Start();
		}

		static void ListenClientConnect()
		{
			while (true)
			{
				Socket ^clientSocket = socket->Accept();
				//clientSocket.Send(Encoding.UTF8.GetBytes("服务器连接成功"));
				Thread ^receiveThread = gcnew Thread(gcnew ParameterizedThreadStart(&ContrForm::ReceiveMessage));
				receiveThread->Start(clientSocket);
			}
		}

		static void ReceiveMessage(Object ^clientSocket)
		{

			Socket ^myClientSocket = (Socket^)clientSocket;
			while (true)
			{
				try
				{
					//通过clientSocket接收数据 
					int  resZero = 0;
					if (myClientSocket->Poll(-1, SelectMode::SelectRead))
					{
						int receiveNumber = myClientSocket->Receive(result);
						if (receiveNumber == 1)
						{
							bool resLight = false;
							resZero = 0;
							if (result[0] == 0x10)
							{
								//open
								resLight = g_this->OpenOrClose(true);
							}
							else if (result[0] == 0x11)
							{
								//close
								resLight = g_this->OpenOrClose(false);
							}
							result[0] = resLight ? 0 : 1;
						}
						else if (receiveNumber <= 0)
						{
							//断开连接
							myClientSocket->Shutdown(SocketShutdown::Both);
							myClientSocket->Close();
							break;
						}
					}
					//Console.WriteLine("接收客户端{0}消息{1}", myClientSocket.RemoteEndPoint.ToString(), Encoding.GetEncoding("GBK").GetString(result, 0, receiveNumber));

				}
				catch (SocketException ^ex)
				{

					myClientSocket->Shutdown(SocketShutdown::Both);
					myClientSocket->Close();
					break;
				}
				catch (Exception ^ex)
				{
					//Console.WriteLine(ex.Message);
					myClientSocket->Shutdown(SocketShutdown::Both);
					myClientSocket->Close();
					break;
				}
			}
		}
#pragma endregion


	private: System::Void timer30s_Tick(System::Object^  sender, System::EventArgs^  e) {

		if (m_dev == NULL)
		{
			int deviceCount = scanForDevices();
			if (deviceCount != 1)
			{
				return;
			}
			m_dev = initDeviceByIndex(0);
		}

		array<System::Diagnostics::Process^> ^ processList = System::Diagnostics::Process::GetProcesses();
		bool bClose = true;
		for each (System::Diagnostics::Process^ var in processList)
		{
			if (var->ProcessName->ToLower() == "mbrighteneroct")
			{
				bClose = false;
			}
		}
		if (bClose)
		{
			OpenOrClose(false);
		}
	}
	private: System::Void btOpen_Click(System::Object^  sender, System::EventArgs^  e) {
		OpenOrClose(true);
	}
	private: System::Void btClose_Click(System::Object^  sender, System::EventArgs^  e) {
		OpenOrClose(false);
	}
	private: System::Void btSave_Click(System::Object^  sender, System::EventArgs^  e) {
		SetDefaultLanguage("ComPort", serialPort1->PortName);
		SetDefaultLanguage("CtrIPPort", Convert::ToString(txtBoxIPPort->Text));

		System::Windows::Forms::DialogResult result = MessageBox::Show("保存后重启生效，是否重启软件？", "确认", MessageBoxButtons::OKCancel, MessageBoxIcon::Question);
		if (result == System::Windows::Forms::DialogResult::OK)
		{
			System::Environment::Exit(0);
		}
	}


	private: System::Void ContrForm_FormClosing(System::Object^  sender, System::Windows::Forms::FormClosingEventArgs^  e) {
		System::Windows::Forms::DialogResult result;
		result = MessageBox::Show("确定退出吗？", "退出", MessageBoxButtons::OKCancel, MessageBoxIcon::Question);
		if (result == System::Windows::Forms::DialogResult::OK)
		{
			laserOff(m_dev);
			System::Environment::Exit(0);
		}
		else
		{
			e->Cancel = true;
		}

	}
	};
}
