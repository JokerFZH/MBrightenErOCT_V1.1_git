#include "AlgorithmObj.h"
#include <vtkImageData.h>
#include "ViewPanel3D.h"
//using namespace std;
#include <iostream>
#include <QFile>
#include <qxmlstream.h>
#if 1
#include <Python.h>
#include <numpy/arrayobject.h> 
#include <numpy/numpyconfig.h>
#include "pythreadstatelock.h"


#if 0
int Pyprocess_readMat(std::string mode, unsigned char* data, unsigned char* DstData,
    int w, int h, int f)
{
    QString  exePath = QApplication::applicationDirPath();
    cout << exePath.toStdString() << endl;
    class PyThreadStateLock PyThreadLock;//获取全局锁
    //初始化使用的变量
    PyObject* pModule = NULL;

    //初始化python系统文件路径，保证可以访问到 .py文件
    PyRun_SimpleString("import sys");
    PyRun_SimpleString("import os");
    PyRun_SimpleString("sys.path.append('./')");
    std::string cmd = "os.chdir('" + exePath.toStdString() + "/algorithm')";
    PyRun_SimpleString(cmd.c_str());

    // 调用python文件名algorithm.py。
    // 在使用这个函数的时候，只需要写文件的名称就可以了。不用写后缀。
    pModule = PyImport_ImportModule("algorithm");
    //pModule = PyImport_ImportModule("algorithm");
    if (pModule == NULL)
    {
        cout << "Can't find the python file!" << endl;
    }

    // 模块的字典列表
    PyObject* pDict = PyModule_GetDict(pModule);
    if (!pDict) {
        printf("Cant find dictionary./n");
        return -1;
    }

    //获取Algorithm类
    PyObject* pClassAlgo = PyDict_GetItemString(pDict, "Algorithm");
    if (!pClassAlgo) {
        printf("Cant find Algorithm class./n");
        return -1;
    }

    // 用元组传入类初始化的参数
    // 该函数不是读取的路径，路径传一个空值
    PyObject* cons_args = PyTuple_New(1);
    PyObject* cons_arg1 = Py_BuildValue("s", "");
    PyTuple_SetItem(cons_args, 0, cons_arg1);
    // 构造实例
    // pClassAlgo类需要初始化读入图片的路径
    // 在初始化时就会执行按路径读图，图片数据存于类变量
    PyObject* pInstanceAlgo = PyObject_CallObject(pClassAlgo, cons_args);
    if (!pInstanceAlgo) {
        printf("Cant find instance./n");
        return -1;
    }


    import_array();

    //int m, n, f;
    //n = size[0];	//width
    //m = size[1];	//height
    //f = size[2];	//frame

    //unsigned char* data = new unsigned char[m * n * f];
    //int p = 0;
    //for (int k = 0; k < f; ++k) {
    //    cv::Mat img = imgs[k];
    //    for (int i = 0; i < m; ++i)
    //    {
    //        for (int j = 0; j < n; ++j)
    //        {
    //            data[p] = img.at<unsigned char>(i, j);
    //            p++;
    //        }
    //    }
    //}

    npy_intp Dims[3] = { f, h, w }; //给定维度信息
    PyObject* PyArray = PyArray_SimpleNewFromData(3, Dims, NPY_UBYTE, data);
    PyObject* ArgArray = PyTuple_New(1);
    PyTuple_SetItem(ArgArray, 0, PyArray);

    //调用类方法，解析传入的图片
    //PyObject* pRes = PyObject_CallMethod(pInstanceAlgo, "resolve_image", cons_args);
    PyObject* resolve_image = PyObject_GetAttrString(pInstanceAlgo, "resolve_image");
    PyObject* pRes = PyObject_CallObject(resolve_image, ArgArray);
    if (!pRes)
    {
        printf("Cant find pRes");
        return -1;
    }


    // 调用带参数的方法，(s)表示字符串类型
    // 加载模型
    // 最后一个参数有两种"denoise"和"seg"，控制选择去噪还是分割
    pRes = PyObject_CallMethod(pInstanceAlgo, "load_model", "(s)", mode.c_str());
    if (!pRes)
    {
        printf("Cant find pRes");
        return -1;
    }
    int res = 1;
    PyArg_Parse(pRes, "i", &res);//转换返回类型
    cout << "res:" << res << endl;//输出结果


    // 加载完模型进行图像的处理
    // 最后一个参数有两种"denoise"和"seg"，控制选择去噪还是分割
    pRes = PyObject_CallMethod(pInstanceAlgo, "model_predict", "(s)", mode.c_str());
    if (!pRes)
    {
        printf("Cant find pRes");
        return -1;
    }


    //处理完的图像由python传numpy数组，转为Mat
    PyObject* Py_result = PyObject_CallMethod(pInstanceAlgo, "get_ResMat", "", "");
    if (!Py_result)
    {
        printf("Cant find Py_result");
        return -1;
    }

    PyArrayObject* Py_array = (PyArrayObject*)Py_result;	// PyObject转为PyArrayObject
    // vector<cv::Mat> imgs_res;	// 如果是用后面的vector保存mat

    //获取矩阵维度
    npy_intp Py_array_shape0 = PyArray_DIM(Py_array, 0); //frame
    npy_intp Py_array_shape1 = PyArray_DIM(Py_array, 1); //height
    npy_intp Py_array_shape2 = PyArray_DIM(Py_array, 2); //width

    int array_frame = Py_array_shape0;
    int array_row = Py_array_shape1;
    int array_col = Py_array_shape2;

    // 创建Mat，拷贝PyArray数据地址
    int img_size[3] = { array_frame, array_row, array_col };
    //cv::Mat res_imgs(3, img_size, CV_8UC1, cv::Scalar::all(0));
    int sizes = array_frame * array_row * array_col;
    //memcpy((uchar*)res_imgs.data, Py_array->data, sizes);
    memcpy((uchar*)DstData, Py_array->data, sizes);

    // 检查数据
    /*
    for (int i = 0; i < array_row; ++i) {
        for (int j = 0; j < array_col; ++j) {
            printf("%i ", res_imgs.at<unsigned char>(4, i, j));
        }
    }
    */

    // 按像素赋值Mat
    /*
    for (npy_intp s = 0; s < (npy_intp)array_frame; s++)
    {
        cv::Mat MatImage(array_row, array_col, CV_8UC1, cv::Scalar::all(0));

        for (npy_intp row = 0; row < (npy_intp)array_row; row++)
        {
            for (npy_intp col = 0; col < (npy_intp)array_col; col++)
            {
                //注意这里的 *((unsigned char *)
                MatImage.at<unsigned char>(row, col) = *((unsigned char *)PyArray_GETPTR3(Py_array, s, row, col));
            }
        }
        imgs_res.push_back(MatImage);
        MatImage.release();
    }
    */


    // 处理完的图像数据存在类变量，执行save_res会进行保存
    // save_res的参数可为空，为空时将保存在原图的路径下，增加前缀 processByDL_
    // save_res的参数不为空时。需要传入保存图片的绝对路径，路径中要有文件名和格式后缀

    // 不需保存则不使用
    /*
    pRes = PyObject_CallMethod(pInstanceAlgo, "save_res", "s", "F:/WRX_student/23.02.07/callingPython/callingPython/processByDL_Stack2.tif");
    if (!pRes)
    {
        printf("Cant find pRes");
        return -1;
    }
    */

}
#endif
int Pyprocess_readMat(const char* mode, unsigned char* data, unsigned char* DstData, int* size,
    long long& AnPixels)
{
    class PyThreadStateLock PyThreadLock;//获取全局锁
    //初始化使用的变量
    PyObject* pModule = NULL;

    //初始化python系统文件路径，保证可以访问到 .py文件
    PyRun_SimpleString("import sys");
    PyRun_SimpleString("import os");
    PyRun_SimpleString("sys.path.append('./')");
    QString  exePath = QApplication::applicationDirPath();
    std::string cmd = "os.chdir('" + exePath.toStdString() + "/algorithm')";
    PyRun_SimpleString(cmd.c_str());

    // 调用python文件名algorithm.py。
      // 在使用这个函数的时候，只需要写文件的名称就可以了。不用写后缀。
    pModule = PyImport_ImportModule("algorithm");
    //pModule = PyImport_ImportModule("algorithm");
    if (pModule == NULL)
    {
        cout << "Can't find the python file!" << endl;
    }

    // 模块的字典列表
    PyObject* pDict = PyModule_GetDict(pModule);
    if (!pDict) {
        printf("Cant find dictionary./n");
        return -1;
    }

    //获取Algorithm类
    PyObject* pClassAlgo = PyDict_GetItemString(pDict, "Algorithm");
    if (!pClassAlgo) {
        printf("Cant find Algorithm class./n");
        return -1;
    }

    // 用元组传入类初始化的参数
    // 该函数不是读取的路径，路径传一个空值
    PyObject* cons_args = PyTuple_New(1);
    PyObject* cons_arg1 = Py_BuildValue("s", "");
    PyTuple_SetItem(cons_args, 0, cons_arg1);
    // 构造实例
    // pClassAlgo类需要初始化读入图片的路径
    // 在初始化时就会执行按路径读图，图片数据存于类变量
    PyObject* pInstanceAlgo = PyObject_CallObject(pClassAlgo, cons_args);
    if (!pInstanceAlgo) {
        printf("Cant find instance./n");
        return -1;
    }


    import_array();

    int m, n, f;
    n = size[0];	//width
    m = size[1];	//height
    f = size[2];	//frame

    //unsigned char *data = new unsigned char[m*n*f];
    //int p = 0;
    //for (int k = 0; k < f; ++k) {
    //	cv::Mat img = imgs[k];
    //	for (int i = 0; i < m; ++i)
    //	{
    //		for (int j = 0; j < n; ++j)
    //		{
    //			data[p] = img.at<unsigned char>(i, j);
    //			p++;
    //		}
    //	}
    //}

    npy_intp Dims[3] = { f, m, n }; //给定维度信息
    PyObject* PyArray = PyArray_SimpleNewFromData(3, Dims, NPY_UBYTE, data);
    PyObject* ArgArray = PyTuple_New(1);
    PyTuple_SetItem(ArgArray, 0, PyArray);

    //调用类方法，解析传入的图片
    //PyObject* pRes = PyObject_CallMethod(pInstanceAlgo, "resolve_image", cons_args);
    PyObject* resolve_image = PyObject_GetAttrString(pInstanceAlgo, "resolve_image");
    PyObject* pRes = PyObject_CallObject(resolve_image, ArgArray);
    if (!pRes)
    {
        printf("Cant find pRes1");
        return -1;
    }

    char* res_s = NULL;
    PyArg_Parse(pRes, "s", &res_s);//转换返回类型
    printf("%s \n", res_s);


    // 调用带参数的方法，(s)表示字符串类型
    // 加载模型
    // 最后一个参数有两种"denoise"和"seg"，控制选择去噪还是分割
    pRes = PyObject_CallMethod(pInstanceAlgo, "load_model", "(s)", mode);
    if (!pRes)
    {
        printf("Cant find pRes2");
        return -1;
    }

    // PyArg_ParseTuple(pRes, "i|s", &res1, &res2);
    PyArg_Parse(pRes, "s", &res_s);//转换返回类型
    //printf("%s \n", PyBytes_AsString(pRes));
    printf("%s\n", res_s);


    // 加载完模型进行图像的处理
    // 最后一个参数有两种"denoise"和"seg"，控制选择去噪还是分割
    pRes = PyObject_CallMethod(pInstanceAlgo, "model_predict", "(s)", mode);
    if (!pRes)
    {
        printf("Cant find pRes3");
        return -1;
    }
    PyArg_Parse(pRes, "s", &res_s);//转换返回类型
    printf("%s \n", res_s);


    //处理完的图像由python传numpy数组，转为Mat
    PyObject* Py_result = PyObject_CallMethod(pInstanceAlgo, "get_ResMat", "", "");
    if (!Py_result)
    {
        printf("Cant find Py_result");
        return -1;
    }

    //处理完的图像由python传numpy数组，转为Mat
    //get_ResMat是获取取阈值后的二值图图
    PyObject* Py_result_thread = PyObject_CallMethod(pInstanceAlgo, "get_ResMat_thread", "", "");
    if (!Py_result_thread)
    {
        printf("Cant find Py_result_thread");
        return -1;
    }

    pRes = PyObject_CallMethod(pInstanceAlgo, "get_volume", "", "");
    if (!pRes)
    {
        printf("Cant find pRes4");
        return -1;
    }

    int volume_pixels = 0;
    PyArg_ParseTuple(pRes, "i|s", &volume_pixels, &res_s);
    printf("%s\n", res_s);
    printf("the volume is %d\n", volume_pixels);
    AnPixels = volume_pixels;

    PyArrayObject* Py_array = (PyArrayObject*)Py_result;	// PyObject转为PyArrayObject
    // vector<cv::Mat> imgs_res;	// 如果是用后面的vector保存mat

    //获取矩阵维度
    npy_intp Py_array_shape0 = PyArray_DIM(Py_array, 0); //frame
    npy_intp Py_array_shape1 = PyArray_DIM(Py_array, 1); //height
    npy_intp Py_array_shape2 = PyArray_DIM(Py_array, 2); //width

    int array_frame = Py_array_shape0;
    int array_row = Py_array_shape1;
    int array_col = Py_array_shape2;

    // 创建Mat，拷贝PyArray数据地址(没有用阈值的原图)
    int sizes = array_frame * array_row * array_col;
    // memcpy((uchar*)DstData, Py_array->data, sizes);

    PyArrayObject* Py_array_thread = (PyArrayObject*)Py_result_thread;	// PyObject转为PyArrayObject
    // 创建Mat，拷贝Py_array_thread数据地址(用阈值后的0，255二值图)
    memcpy((uchar*)DstData, Py_array_thread->data, sizes);


    // 检查数据
    /*
    for (int i = 0; i < array_row; ++i) {
        for (int j = 0; j < array_col; ++j) {
            printf("%i ", res_imgs.at<unsigned char>(4, i, j));
        }
    }
    */

    // 按像素赋值Mat
    /*
    for (npy_intp s = 0; s < (npy_intp)array_frame; s++)
    {
        cv::Mat MatImage(array_row, array_col, CV_8UC1, cv::Scalar::all(0));

        for (npy_intp row = 0; row < (npy_intp)array_row; row++)
        {
            for (npy_intp col = 0; col < (npy_intp)array_col; col++)
            {
                //注意这里的 *((unsigned char *)
                MatImage.at<unsigned char>(row, col) = *((unsigned char *)PyArray_GETPTR3(Py_array, s, row, col));
            }
        }
        imgs_res.push_back(MatImage);
        MatImage.release();
    }
    */


    // 处理完的图像数据存在类变量，执行save_res会进行保存
    // save_res的参数可为空，为空时将保存在原图的路径下，增加前缀 processByDL_
    // save_res的参数不为空时。需要传入保存图片的绝对路径，路径中要有文件名和格式后缀

    // 不需保存则不使用
    /*
    pRes = PyObject_CallMethod(pInstanceAlgo, "save_res", "s", "F:/WRX_student/23.02.07/callingPython/callingPython/processByDL_Stack2.tif");
    if (!pRes)
    {
        printf("Cant find pRes");
        return -1;
    }
    */

    //恢复工作路径
   // QString  exePath = QApplication::applicationDirPath();
     cmd = "os.chdir('" + exePath.toStdString() + "')";
    PyRun_SimpleString(cmd.c_str());
}
/*
需要在程序启动初始化时执行该函数，只调用一次
*/
void PythonInit(const WCHAR* PythonPath)
{
    QString  exePath = QApplication::applicationDirPath();
    
    // 设置python.exe的路径，防止找错python版本
    Py_SetPythonHome(PythonPath);

    qInfo() << "Py_SetPythonHome  end"; 
    if (!Py_IsInitialized())
    {
        qInfo() << "Py_IsInitialized  end";
        //1.初始化Python解释器，这是调用操作的第一步
        Py_Initialize();
        qInfo() << "Py_Initialize  end";
        if (!Py_IsInitialized()) {
            printf("Initial Python failed!");
        }
        else {

            PyRun_SimpleString("import sys");
            PyRun_SimpleString("sys.path.append('./')");

            qInfo() << "PyRun_SimpleString  end";
            // 初始化线程支持
            PyEval_InitThreads();
            // 启动子线程前执行，为了释放PyEval_InitThreads获得的全局锁，否则子线程可能无法获取到全局锁。
            PyEval_ReleaseThread(PyThreadState_Get());
            printf("Initial Python Success!");
        }
    }

    qInfo() << "Py_IsInitialized  end";

}
#endif
AlgorithmObj::AlgorithmObj(QObject* parent ) : QThread(parent)
{
    QFile file;         //需要打开的文件
    QString nodename;   //节点的名字
    QString OutPut;     //最终输出的内容
    QString str = qApp->applicationDirPath() + "/System.xml";

    file.setFileName(str);   //查找xml文件的路径
    if (!file.exists())
    {
        
    }
    PythonPath = "D:\\anaconda3_oct\\envs\\tensorflow200";
    if (file.exists() && file.open(QIODevice::ReadOnly | QIODevice::Text))   //打开文件
    {
        QXmlStreamReader xmlreader(&file);   //读取xml文件的迭代器
        xmlreader.readNextStartElement();
        while (!xmlreader.atEnd() || !xmlreader.hasError())   //当文件没有结束且没有出错执行下面的代码
        {
            xmlreader.readNextStartElement();          //找到非根节点下的第一个子节点
            nodename = xmlreader.name().toString();    //第一个子节点Data
            if (nodename == "PythonPath")
            {
                PythonPath = xmlreader.readElementText();
            }
        }
    }
    Res = 0;
}
void AlgorithmObj::run()
{
 //test 使用放开
#if 0
    memcpy(dstData, srcData, dim[0] * dim[1] * dim[2]);
    emit end();
    return;
#endif
    AnPixels = 0;
    qInfo() << "Python Path:  "<<PythonPath;

    PythonInit(PythonPath.toStdWString().c_str());
    qInfo() << "PythonInit end";
    Res=Pyprocess_readMat(modeFunc.c_str(), srcData, dstData, dim,        AnPixels);

    qInfo() << "Pyprocess_readMat end ,Res = "<< Res;
    emit end();

}