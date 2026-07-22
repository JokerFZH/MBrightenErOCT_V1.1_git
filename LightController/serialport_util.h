#include <time.h>
namespace SerialPortWrapper {

	using namespace System;
	using namespace System::IO::Ports;
	using namespace System::Threading;
	using namespace System::Windows::Forms;

	public ref class SerialPortConn {

		//find serial port
	public:array<Object^>^ findPorts() {
		return SerialPort::GetPortNames();
	}

		   //init serial port
	public:bool initSerialPort(SerialPort^ serialPort, String^ portname, int baudrate) {
		try {
			if (!serialPort->IsOpen) 
			{
				serialPort->PortName = portname;
				serialPort->BaudRate = baudrate;
				serialPort->Open();
				return true;
			}
		}
		catch (Exception^ ex) {
			System::Windows::Forms::MessageBox::Show("Warning: "+ex->Message, "Warning", MessageBoxButtons::OK, MessageBoxIcon::Warning);
			return false;
		}
		return true;
	}

		   //close serial port
	public:bool closeSerialPort(SerialPort^ serialport) {
		try {
			if (serialport->IsOpen) {
				serialport->Close();
				return true;
			}
		}
		catch (UnauthorizedAccessException^) {
			return false;
		}
	}

		   //send message
	public:bool sendMsg(SerialPort^ serialport, array<Byte>^ sendArray) {
		try {
			serialport->Write(sendArray, 0, 10);
			return true;
		}
		catch (UnauthorizedAccessException^) {
			return false;
		}

	}

		   //send laser message
	public:bool laser_sendMsg(SerialPort^ serialport, array<Byte>^ sendArray) {
		try {
			serialport->Write(sendArray, 0, 8);
			return true;
		}
		catch (UnauthorizedAccessException^) {
			return false;
		}

	}

		   //receive message
	public:bool receiveMsg(SerialPort^ serialport, array<Byte>^ receiveArray) {
		try {
			clock_t t;
            t = clock();
			while (true) {
				if (serialport->BytesToRead > 0) {
					serialport->Read(receiveArray, 0, serialport->BytesToRead);
					break;
				}
				System::Threading::Thread::Sleep(200);
				if(clock() - t > 30000){
					return false;
				}
			}
			return true;
		}
		catch (UnauthorizedAccessException^) {
			return false;
		}
	}
	};
}