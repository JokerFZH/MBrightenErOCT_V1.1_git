#include "ContrForm.h"

//
//
//private static void ListenClientConnect()
//{
//	while (true)
//	{
//		Socket clientSocket = serverSocket.Accept();
//		Thread receiveThread = new Thread(ReceiveMessage);
//		clientSocket.Send(Encoding.GetEncoding("GBK").GetBytes("00000124SX27|1529"));
//		receiveThread.Start(clientSocket);
//	}
//}
//
///// <summary>
///// 接收消息
///// </summary>
///// <param name="clientSocket"></param>
//private static void ReceiveMessage(object clientSocket)
//{
//	Socket myClientSocket = (Socket)clientSocket;
//	while (true)
//	{
//		try
//		{
//			//通过clientSocket接收数据 
//			int receiveNumber = myClientSocket.Receive(result);
//			Console.WriteLine("接收客户端{0}消息{1}", myClientSocket.RemoteEndPoint.ToString(), Encoding.GetEncoding("GBK").GetString(result, 0, receiveNumber));
//			Console.WriteLine("返回数据");
//		}
//		catch (Exception ex)
//		{
//			Console.WriteLine(ex.Message);
//			myClientSocket.Shutdown(SocketShutdown.Both);
//			myClientSocket.Close();
//			break;
//		}
//	}
//}
