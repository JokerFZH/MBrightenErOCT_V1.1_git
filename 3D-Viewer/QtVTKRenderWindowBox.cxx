#include "QtVTKRenderWindowBox.h"
#include "vtkRenderWindow.h"
#include "vtkRenderWindowInteractor.h"
#include "vtkCommand.h"
#include "vtkOpenGLRenderWindow.h"
#include "vtkGenericOpenGLRenderWindow.h"


#include <vtkSphereSource.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkSphereSource.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkProperty.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkWindowToImageFilter.h>

#include <QVBoxLayout>
// #include <QStackedLayout>
#include <QResizeEvent>
#include <QVTKInteractorAdapter.h>
#include <QVTKInteractor.h>
#include <QImage>
#include <QPainter>
#include <QCoreApplication>

#include <vtkImageData.h>
#include <vtkObject.h>

/**
 * An extension of QVTKOpenGLNativeWidget that handles saving screenshots
 */
class QVTKOpenGLNativeWidgetWithScreenshot : public QVTKOpenGLNativeWidget
{
public:
  QVTKOpenGLNativeWidgetWithScreenshot(QtVTKRenderWindowBox *parent)
    : QVTKOpenGLNativeWidget(parent)
  {
    m_Parent = parent;
	// 初始化缓存变量
	m_ImageCacheValid = false;
	m_LastWidth = 0;
	m_LastHeight = 0;
  }

  virtual void paintGL() override
  {
    if(m_NeedRender)
      {
      this->renderWindow()->Render();
      m_NeedRender = false;
      }

    QVTKOpenGLNativeWidget::paintGL();
    if (m_ScreenshotRequest.isNull() ) return;
    if(m_ScreenshotRequest.size())
      {
      QImage img = this->grabFramebuffer();
      img.save(m_ScreenshotRequest);
      m_ScreenshotRequest = QString();
      }
  }

  virtual bool event(QEvent* evt) override
  {
    // Touch events on the Mac touchpad seem to confuse VTK interactors. We let Qt handle them
    // as mouse events instead.
    if(evt->type() == QEvent::TouchBegin || evt->type() == QEvent::TouchEnd ||
       evt->type() == QEvent::TouchUpdate || evt->type() == QEvent::TouchCancel)
      {
      return false;
      }
    else
      {
      return QVTKOpenGLNativeWidget::event(evt);
      }
  }

  virtual void setScreenshotRequest(const QString &s)
  {
    m_ScreenshotRequest = s;
  }

  virtual void setNeedRender()
  {
    m_NeedRender = true;
  }

private:
  bool m_NeedRender = false;
  QtVTKRenderWindowBox *m_Parent;
  QString m_ScreenshotRequest;
};

/** QWidget that renders VTK output rendered offscren using OsMESA */
class QtVTKOffscreenMesaWidget : public QWidget
{
public:
  QtVTKOffscreenMesaWidget(QWidget *parent) : QWidget(parent)
    {
    m_InteractorAdapter = new QVTKInteractorAdapter(this);
    m_InteractorAdapter->SetDevicePixelRatio(this->devicePixelRatio());
    }

  void SetRenderWindow(vtkRenderWindow *rwin)
    {
    m_RenderWindow = rwin;
    m_ImageFilter = vtkSmartPointer<vtkWindowToImageFilter>::New();
    m_ImageFilter->SetInput(m_RenderWindow);
	
	// 重置缓存
	m_ImageCacheValid = false;
    }

  vtkRenderWindow *GetRenderWindow()
    {
    return m_RenderWindow;
    }

  void paintEvent(QPaintEvent *evt) override
    {
		int currentWidth = this->width();
		int currentHeight = this->height();
  
		// 检查是否需要更新缓存
		bool needUpdate = !m_ImageCacheValid || 
						m_LastWidth != currentWidth || 
						m_LastHeight != currentHeight;
  
		if (needUpdate) {
			m_RenderWindow->SetSize(currentWidth, currentHeight);
			m_RenderWindow->Render();
			m_ImageFilter->Modified();
			m_ImageFilter->Update();
    
			// 缓存图像数据
			m_CachedImageData = m_ImageFilter->GetOutput();
			m_CachedImageData->Register(nullptr); // 增加引用计数
			m_ImageCacheValid = true;
			m_LastWidth = currentWidth;
			m_LastHeight = currentHeight;
		}
  
		// 使用缓存的图像数据
		vtkImageData *id = m_CachedImageData;
  
		QImage img((const unsigned char *) id->GetScalarPointer(), 
					id->GetDimensions()[0], id->GetDimensions()[1], 
					3 * id->GetDimensions()[0], QImage::Format_RGB888);

		QPainter p(this);
		p.drawImage(0, 0, img.mirrored());
		std::cout << "Paint completed" << std::endl;
    }

  void processEvent(QEvent *evt) 
    {
    if(m_RenderWindow)
      {
      m_InteractorAdapter->ProcessEvent(evt, m_RenderWindow->GetInteractor());
      this->update();
      }
    }

  void mousePressEvent(QMouseEvent *evt) override
    {
    processEvent(evt);
    }

  void mouseMoveEvent(QMouseEvent *evt) override
    {
    processEvent(evt);
    }

  void mouseReleaseEvent(QMouseEvent *evt) override
    {
    processEvent(evt);
    }

  void enterEvent(QEnterEvent *evt) override
    {
    processEvent(evt);
    }

  void leaveEvent(QEvent *evt) override
    {
    processEvent(evt);
    }

protected:

  vtkSmartPointer<vtkRenderWindow> m_RenderWindow;
  vtkSmartPointer<vtkWindowToImageFilter> m_ImageFilter;
  QVTKInteractorAdapter *m_InteractorAdapter;
 
}; 


QtVTKRenderWindowBox::QtVTKRenderWindowBox(QWidget *parent) :
  QWidget(parent)
{
  // Create a sphere
  sphereSource = vtkSmartPointer<vtkSphereSource>::New();
  sphereSource->SetCenter(0.0, 0.0, 0.0);
  sphereSource->SetRadius(5.0);
  sphereSource->SetPhiResolution(100);
  sphereSource->SetThetaResolution(100);

  mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  mapper->SetInputConnection(sphereSource->GetOutputPort());

  actor = vtkSmartPointer<vtkActor>::New();
  actor->SetMapper(mapper);
  actor->GetProperty()->SetColor(1.0, 0.0, 0.0);

  renderer = vtkSmartPointer<vtkRenderer>::New();
  renderer->AddActor(actor);
  renderer->ResetCamera();
  renderer->SetBackground(0.2,0.2,0.0);

  // Create an internal GL rendering widget
  auto *iw = new QVTKOpenGLNativeWidgetWithScreenshot(this);
  iw->setRenderWindow(vtkNew<vtkGenericOpenGLRenderWindow>());
  iw->renderWindow()->AddRenderer(renderer);
  iw->setObjectName("internalWidget");
  m_InternalWidget = iw;

  // Create an internal layout without margins
  auto *lo = new QVBoxLayout(this);
  lo->setContentsMargins(0,0,0,0);
  lo->setSpacing(0);
  lo->addWidget(m_InternalWidget);
  this->setLayout(lo);
}

//void QtVTKRenderWindowBox::connectITK(itk::Object *src, const itk::EventObject &ev, const char *slot)
//{
//  LatentITKEventNotifier::connect(src, ev, this, slot);
//}

//void QtVTKRenderWindowBox::SetRenderer(AbstractVTKRenderer *renderer)
//{
//  m_Renderer = renderer;
//  if(m_Renderer)
//  {
//    auto *iw = dynamic_cast<QVTKOpenGLNativeWidgetWithScreenshot *>(m_InternalWidget);
//    m_Renderer->SetRenderWindow(iw->renderWindow());
//
//    //connectITK(m_Renderer, ModelUpdateEvent());
//  }
//}

vtkRenderWindow *QtVTKRenderWindowBox::GetRenderWindow()
{
    auto *iw = dynamic_cast<QVTKOpenGLNativeWidgetWithScreenshot *>(m_InternalWidget);
    return iw->renderWindow();
}

QWidget *QtVTKRenderWindowBox::GetInternalWidget()
{
  //return m_InternalWidget;
    return 0;
}

void QtVTKRenderWindowBox::resizeEvent(QResizeEvent *evt)
{
  //// Handle changes in VPPR
  //if(m_Renderer)
  //  m_Renderer->OnWindowResize(evt->size().width(), evt->size().height(),
  //                             this->devicePixelRatio());
}

void QtVTKRenderWindowBox::RendererCallback(vtkObject *src, unsigned long event, void *)
{
  if(event == vtkCommand::RenderEvent)
    {
    this->update();
    }
}

void QtVTKRenderWindowBox::enterEvent(QEnterEvent *)
{
  if(m_GrabFocusOnEntry)
    this->m_InternalWidget->setFocus();
}

void QtVTKRenderWindowBox::leaveEvent(QEvent *)
{
  if(m_GrabFocusOnEntry)
    this->m_InternalWidget->clearFocus();
}

bool QtVTKRenderWindowBox::SaveScreenshot(std::string filename)
{


  this->update();
  return true;
  }

//void QtVTKRenderWindowBox::onModelUpdate(const EventBucket &b)
//{
//  m_Renderer->Update();
//
//#ifndef VTK_OPENGL_HAS_OSMESA
//  auto *iw = dynamic_cast<QVTKOpenGLNativeWidgetWithScreenshot *>(m_InternalWidget);
//  iw->setNeedRender();
//  iw->update();
//#else
//  this->update();
//#endif
//}

~QtVTKRenderWindowBox()
{
  if (m_CachedImageData) {
    m_CachedImageData->UnRegister(nullptr);
    m_CachedImageData = nullptr;
  }
}


