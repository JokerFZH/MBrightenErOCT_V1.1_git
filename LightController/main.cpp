using namespace std;
using namespace System;
using namespace System::IO;
using namespace System::Threading;


#include"ContrForm.h"

using namespace LightController;


[STAThreadAttribute]
int main(array<System::String ^> ^args)
{
	Process ^current = Process::GetCurrentProcess();
	array<Process^> ^processes = Process::GetProcessesByName(current->ProcessName);

	if (processes->Length >= 2)
	{
		MessageBox::Show(nullptr, "Application is running!", current->ProcessName, MessageBoxButtons::OK, MessageBoxIcon::Warning);
		//   提示信息，可以删除。   
		Application::Exit();//退出程序  
		return 0;
	}

	// Enabling Windows XP visual effects before any controls are created
	Application::EnableVisualStyles();
	Application::SetCompatibleTextRenderingDefault(false);

	// Create the main window and run it
	Application::Run(gcnew ContrForm());
	//System::String^ img_dir = "E:\\test\\GPU_processed\\data";
	//Application::Run(gcnew gallery(img_dir, 400));
	return 0;

}