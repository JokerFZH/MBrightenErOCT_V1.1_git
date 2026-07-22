#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <ctime>
using namespace std;

// util for saving the data to disk
class Util
{
public:
	template <typename T>
	static std::string to_string(T value)
	{
		std::ostringstream os ;
		os << value ;
		return os.str() ;
	}

	template <typename T>
	static bool saveFrameData2File(std::vector<T> frameData, std::string filename, int length)
	{
		try
		{
			std::ofstream myfile;
			myfile.open (filename);
			std::string data = "00";
			std::stringstream ss;
			for(int i = 0; i < frameData.size(); i++)
			{
				if (i!=0 && i%length == 0)
				{
					ss << '\n';
				}
				ss << frameData.at(i);
				ss << '\t';
			}

			data = ss.str();
			myfile << data;
			myfile.flush();
			myfile.close();
			return true;
		} catch (std::exception &ex) {
			throw std::invalid_argument("Util saveFrameData2File error");
		}	
	}
	static bool saveFrameData2BinFile(unsigned short *data, size_t data_len,std::string filename)
	{
		try
		{
			std::ofstream myfile(filename, ios::out | ios::binary);
			if (myfile.is_open())
			{
				myfile.write((char*)(data), sizeof(short)*data_len);
				myfile.close();
			}
			return true;
		}
		catch (std::exception &ex) {
			throw std::invalid_argument("Util saveFrameData2BinFile error");
		}
	}
	
	static bool saveFrameData2BinFile(std::vector<unsigned short> &frameData, std::string filename)
	{
		//CTR_LOGGER_TRACE<<__FUNCTION__<<"TRACE: "<<__FUNCTION__<< " \n"<< filename<<std::endl;
		try
		{
			//ofstream logfile("data_log.txt",ofstream::app);
			size_t  data_len = frameData.size();
			///CTR_LOGGER_TRACE<<__FUNCTION__<<"	data_len:"<<data_len;
			//logfile<<__FUNCTION__<<"	save to bin file, size:	"<<data_len<<endl;
			//logfile.close();
			unsigned short* data = frameData.data();
			std::ofstream myfile(filename, ios::out | ios::binary);

			if (myfile.is_open())
			{
				myfile.write ((char*)(data), sizeof(short)*data_len);
				myfile.close();
			}
			return true;
		} catch (std::exception &ex) {
			throw std::invalid_argument("Util saveFrameData2BinFile error");
		}
	}

	static std::string currentDateTime() {
		time_t     now = time(0);
		struct tm  tstruct;
		char       buf[100];
		 localtime_s(&tstruct, &now);
		// Visit http://en.cppreference.com/w/cpp/chrono/c/strftime
		// for more information about date/time format
		strftime(buf, sizeof(buf), "%Y-%m-%d %X", &tstruct);
		buf[strlen(buf)] = ' ';
		sprintf_s(&buf[strlen(buf)],100- strlen(buf)-1,"%i", clock());

		return buf;
	}

	static 	void readBin2Vec(std::vector<unsigned short>& raw_data, std::string fname)
	{
		unsigned short i;
		ifstream infile(fname, ios::binary);
		if (!infile)
		{
			cerr << "Can't open file " << fname << " for reading" << endl; exit(EXIT_FAILURE);
		}
		cout << "Opened binary file " << fname << " for reading." << endl;
		while (infile.read(reinterpret_cast<char *>(&i), sizeof(i)))
		{
			raw_data.push_back(i);
		}
		infile.close();
	}
};

