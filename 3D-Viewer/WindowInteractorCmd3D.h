#pragma once

#ifndef  __WindowInteractorCmd3D__
#define __WindowInteractorCmd3D__


#include <QWidget>
class WindowInteractorCmd3D
{
};


#include <vtkCommand.h>
#include "vtkBoxRepresentation.h"
#include "vtkActor.h"
#include "vtkBoxWidget2.h"
#include "vtkVolume.h"
#include "vtkTransform.h"
#include "vtkPlanes.h"
#include "vtkGPUVolumeRayCastMapper.h"
#include "vtkPlane.h"
#include <vtkRenderer.h>

#include "ViewPanel3D.h"

#include <vtkSphereSource.h>
#include <vtkPolyDataMapper.h>
#include <vtkRendererCollection.h>
#include <vtkProperty.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkLineSource.h>
#include <vtkLODActor.h>
#include <vtkTextActor.h>
#include <vtkTextProperty.h>
#include <vtkActor2DCollection.h>
#include <vtkBillboardTextActor3D.h>
#include <vtkTextActor3D.h>
#include <vtkVectorText.h>
#include <vtkFollower.h>

#include "vtkRenderWindow.h"
#include "vtkRenderer.h"
#include "vtkRenderWindowInteractor.h"
#include "vtkVolumePicker.h"
#include "vtkActor.h"
#include "vtkInteractorStyleTrackballCamera.h"
#include "vtkPropPicker.h"

using namespace std;

class vtkBoxCallback : public vtkCommand
{
    vtkBoxCallback()
    {
        m_planes = vtkPlanes::New();
    }
    vtkPlanes* m_planes;
    vtkRenderer* reader;
    vtkVolumeMapper* m_mapper;
    ViewPanel3D* m_view;
public:
    static vtkBoxCallback* New()
    {
        return new vtkBoxCallback;
    }

    vtkPlanes* GetPlanes()
    {
        return m_planes;
    }
    vtkSmartPointer<vtkVolume> m_actor;

    void SetReader(vtkRenderer* reader)
    {
        this->reader = reader;
    }
    void SetMapper(vtkVolumeMapper* mapper)
    {
        m_mapper = mapper;
    }

    void SetView(ViewPanel3D* view)
    {
        m_view = view;
    }
    void SetActor(vtkSmartPointer<vtkVolume> actor)
    {
        m_actor = actor;
    }

    virtual void Execute(vtkObject* caller, unsigned long, void*)
    {
        //vtkSmartPointer<vtkBoxWidget2> boxWidget =
        //    dynamic_cast<vtkBoxWidget2*>(caller);
        //vtkSmartPointer<vtkTransform> t =    vtkSmartPointer<vtkTransform>::New();

        //dynamic_cast<vtkBoxRepresentation*>(boxWidget->GetRepresentation())->GetTransform(t);
        //this->m_actor->SetUserTransform(t);

        vtkBoxWidget2* boxWdget = vtkBoxWidget2::SafeDownCast(caller);
        ((vtkBoxRepresentation*)boxWdget->GetRepresentation())->GetPlanes(m_planes);

        vtkVolumeCollection* ders = reader->GetVolumes();
        int num = ders->GetNumberOfItems();

        for (int i = 0; i < num; ++i)
        {
            vtkVolume* vol = (vtkVolume*)ders->GetItemAsObject(i);
            vol->GetMapper()->SetClippingPlanes(m_planes);
        }
        //this->m_mapper->SetClippingPlanes(m_planes);

        //保存6条边缘胡切割长度
        int planesNum = m_planes->GetNumberOfPlanes();

        double* dbBound = boxWdget->GetRepresentation()->GetBounds();
        vtkPoints* dd = m_planes->GetPoints();
        double ClippingSize[6];
        for (int i = 0; i < planesNum; ++i)
        {
            vtkPlane* pl = m_planes->GetPlane(i);
            double o3[3], n3[3];
            pl->GetOrigin(o3);
            pl->GetNormal(n3);


            if (i == 0) //x   n3:1,0,0  
            {
                ClippingSize[i] = o3[0];
            }
            else if (i == 1)//x   n3:-1,0,0  
            {
                ClippingSize[i] = o3[0];
            }
            else if (i == 2) //x   n3:0,1,0  
            {
                ClippingSize[i] = o3[1];// > dbBound[i] ? abs(o3[1] - dbBound[i]) : 0;
            }
            else if (i == 3)//x   n3:0,-1,0  
            {
                ClippingSize[i] = o3[1];// < dbBound[i] ? abs(o3[1] - dbBound[i]) : 0;
            }
            else if (i == 4) //x   n3:0,0,1  
            {
                ClippingSize[i] = o3[2];// > dbBound[i] ? abs(o3[2] - dbBound[i]) : 0;
            }
            else if (i == 5)//x   n3:0,0,-1  
            {
                ClippingSize[i] = o3[2];// < dbBound[i] ? abs(o3[2] - dbBound[i]) : 0;
            }
        }
        m_view->refreshClipping(ClippingSize);

        //    qDebug() << ClippingSize[0] << " "
        //<< ClippingSize[1] << " "
        //<< ClippingSize[2] << " "
        //<< ClippingSize[3] << " "
        //<< ClippingSize[4] << " "
        //<< ClippingSize[5] << " ";
    }

    ~vtkBoxCallback()
    {
        m_planes->Delete();
    }
};




//实时Picker 显示标记
class vtkMyMouseCommandPicker : public vtkCommand
{
public:
    static vtkMyMouseCommandPicker* New()
    {
        return new vtkMyMouseCommandPicker;
    }

    //A function to point an actor along a vector
    void PointCone(vtkActor* actor, double nx, double ny, double nz)
    {
        actor->SetOrientation(0.0, 0.0, 0.0);
        double n = std::sqrt(nx * nx + ny * ny + nz * nz);
        if (nx < 0.0)
        {
            actor->RotateWXYZ(180, 0, 1, 0);
            n = -n;

        }
        actor->RotateWXYZ(180, (nx + n) * 0.5, ny * 0.5, nz * 0.5);
    }

    virtual void Execute(vtkObject* caller, unsigned long eventId, void* callData)
    {
        //renWin->HideCursor();
        int x, y;
        iren->GetEventPosition(x, y);
        picker->Pick(x, y, 0, ren);
        picker->GetPickPosition(pickerPos);
        // std::cout << p[0] << " " << p[1] << " " << p[2] << std::endl;
        double n[3];
        picker->GetPickNormal(n);
        redCone->SetPosition(pickerPos[0], pickerPos[1], pickerPos[2]);
        PointCone(redCone, n[0], n[1], n[2]);
        greenCone->SetPosition(pickerPos[0], pickerPos[1], pickerPos[2]);
        PointCone(greenCone, -n[0], -n[1], -n[2]);
        iren->Render();
    }

    vtkRenderWindow* renWin;
    vtkRenderer* ren;
    vtkRenderWindowInteractor* iren;
    vtkVolumePicker* picker;
    vtkActor* redCone;
    vtkActor* greenCone;
    double pickerPos[3];
};


/// <summary>
/// 双击绘制 线段
/// </summary>
class vtkMyMouseCommandDrawPoint : public vtkCommand
{
private:
    vtkMyMouseCommandDrawPoint()
    {
        lineName = "";
    }

public:
    static vtkMyMouseCommandDrawPoint* New()
    {
        return new vtkMyMouseCommandDrawPoint;
    }
    void setLineName(string lineName)
    {
        this->lineName = lineName;
        if (m_maplineSource.find(lineName) == m_maplineSource.end()
            || m_maplineSource[lineName] == NULL)
        {
            m_maplineSource[lineName] = vtkSmartPointer<vtkLineSource>::New();
        }
    }
    vtkActor* FindActor(string name ,int regType = 0)
    {
        vtkActorCollection* actors = m_pRender->GetActors();
        int i = 0;
        do
        {
            vtkActor* act = static_cast<vtkActor*> (actors->GetItemAsObject(i));
            if (regType == 0)
            {
                if (act->GetObjectName() == name)
                {
                    return act;
                }
            }
            else
            {
                if (act != NULL && act->GetObjectName().find(name) != act->GetObjectName().npos)
                {
                    return act;
                }
            }
            ++i;
        } while (i < actors->GetNumberOfItems());
        return NULL;
    }
    double Distance(double p1[3], double p2[3])
    {
        double s = 0;
        for (int i = 0; i < 3; i++)
        {
            s = s + pow((p1[i] - p2[i]), 2);
        }
        double d = sqrt(s);
        return d;
    }

    double getLinePointsLen()
    {
        double len = 0;
        vtkPoints* points = m_linePoints[lineName];
        for (int i = 1; i < points->GetNumberOfPoints(); ++i)
        {
            double p1[3], p2[3];
            points->GetPoint(i - 1, p1);
            points->GetPoint(i, p2);
            len += Distance(p1, p2);
        }

        return len;
    }
    virtual void Execute(vtkObject* caller, unsigned long eventId, void* callData)
    {
        if (lineName == "") return;

        vtkSmartPointer<vtkLineSource> lineSourceCur = m_maplineSource[lineName];;

        vtkSmartPointer<vtkSphereSource> sphereSource =
            vtkSmartPointer<vtkSphereSource>::New();
        sphereSource->SetRadius(1);
        sphereSource->Update();

        vtkSmartPointer<vtkPolyDataMapper> mapper =
            vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputConnection(sphereSource->GetOutputPort());

        if (m_linePoints[lineName] == NULL)
        {
            m_linePoints[lineName] = vtkPoints::New();
            m_linePoints[lineName]->SetDataType(VTK_DOUBLE);
        }
        int num = m_linePoints[lineName]->GetNumberOfPoints();
        num++;

        vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
        actor->SetMapper(mapper);
        actor->SetPosition(picker->pickerPos);
        actor->SetScale(1);
        actor->GetProperty()->SetColor(1.0, 0.0, 0.0);
        string str = lineName + "_point_" + to_string(num);
        actor->SetObjectName(str.c_str());
        m_pRender->AddActor(actor);

        m_linePoints[lineName]->InsertNextPoint(picker->pickerPos);

        if (num == 2)
        {
            lineSourceCur->SetPoints(m_linePoints[lineName]);
        }
        lineSourceCur->Modified();

        vtkActor* lineActor = FindActor(lineName);
        if (NULL == lineActor)
        {
            vtkSmartPointer<vtkPolyDataMapper> tubeMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
            tubeMapper->SetInputConnection(/*tubeFilter*/lineSourceCur->GetOutputPort());
            vtkSmartPointer<vtkActor> lineActor = vtkSmartPointer<vtkActor>::New();
            lineActor->SetMapper(tubeMapper);
            lineActor->SetObjectName(lineName);
            lineActor->GetProperty()->SetLineWidth(2);
            lineActor->GetProperty()->SetColor(0.8, 0, 0);
            m_pRender->AddActor(lineActor);

            vtkSmartPointer<vtkVectorText> text3D = vtkSmartPointer<vtkVectorText>::New();
            vtkSmartPointer < vtkPolyDataMapper> text3DMapper = vtkSmartPointer < vtkPolyDataMapper>::New();
            text3DMapper->SetInputConnection(text3D->GetOutputPort());

            vtkSmartPointer < vtkFollower > text3DActor = vtkSmartPointer < vtkFollower >::New();
            text3DActor->SetMapper(text3DMapper);
            text3DActor->SetObjectName(lineName + "text_len");
            //设置道具在3D世界坐标系中的位置。（文字左下角坐标）
            text3DActor->GetProperty()->SetColor(1, 0.0, 0.0);
            text3DActor->SetScale(3, 3, 3);
            text3DActor->SetCamera(m_pRender->GetActiveCamera());
            m_pRender->AddActor(text3DActor);
        }


        vtkActor* lineLenActor = static_cast<vtkActor*> (FindActor(lineName + "text_len"));
        if (NULL != lineLenActor)
        {
            QString str = QString("%1:%2").arg(lineName.c_str()).arg(getLinePointsLen());
            ((vtkVectorText*)lineLenActor->GetMapper()->GetInputAlgorithm())
                ->SetText(str.toStdString().c_str());
            lineLenActor->SetPosition(picker->pickerPos[0] + 3, picker->pickerPos[1] + 3, picker->pickerPos[2] + 3);

            lineLenActor->Modified();
        }
        
        m_pRender->Render();
        this->Interactor->GetRenderWindow()->GetRenderers()->GetFirstRenderer()->AddActor(actor);
    }
    void DelLine(string lineName)
    {
        m_linePoints[lineName] = NULL;

        m_maplineSource[lineName] = NULL;

        vtkActor* lineActor = FindActor(lineName);
        m_pRender->RemoveActor(lineActor);
        lineActor = FindActor(lineName + "text_len");
        m_pRender->RemoveActor(lineActor);

         

        lineActor = FindActor(lineName + "_point_",1);
        while(lineActor!= NULL)
        {
            m_pRender->RemoveActor(lineActor);
            lineActor = FindActor(lineName + "_point_",1);
        }

    }

    void ChangeLinePos(string lineName, int PointId, double pos[3])
    {
        if (m_linePoints[lineName] == NULL || m_maplineSource[lineName] == NULL)
        {
            return;
        }
        m_linePoints[lineName]->SetPoint(PointId - 1, pos);
        
        m_maplineSource[lineName]->Modified();


        vtkActor* lineLenActor = static_cast<vtkActor*> (FindActor(lineName + "text_len"));
        if (NULL != lineLenActor)
        {
            QString str = QString("%1:%2").arg(lineName.c_str()).arg(getLinePointsLen());
            ((vtkVectorText*)lineLenActor->GetMapper()->GetInputAlgorithm())
                ->SetText(str.toStdString().c_str());

            double* pos = m_linePoints[lineName]->GetPoint(m_linePoints[lineName]->GetNumberOfPoints() - 1);
            lineLenActor->SetPosition(pos[0] + 3, pos[1] + 3, pos[2] + 3);
            lineLenActor->Modified();
        }
    }
    vtkRenderWindowInteractor* Interactor;
    vtkRenderer* m_pRender;
    vtkMyMouseCommandPicker* picker;
    std::map<string, vtkPoints*> m_linePoints;

    std::map<string, vtkSmartPointer<vtkLineSource>> m_maplineSource;
    std::string lineName;

};


/// <summary>
/// 鼠标选中线段端点，移动并且修改线段
/// </summary>
class MouseInteractorMovePointer : public vtkInteractorStyleTrackballCamera
{
public:
    static MouseInteractorMovePointer* New();
    vtkTypeMacro(MouseInteractorMovePointer, vtkInteractorStyleTrackballCamera);
    virtual void OnLeftButtonDown()
    {
        if (drawPoint == nullptr)
        {
            vtkInteractorStyleTrackballCamera::OnLeftButtonDown();
            return;
        }
        int* clickPos = this->GetInteractor()->GetEventPosition();

        // Pick from this location.
        vtkSmartPointer<vtkPropPicker>  picker =
            vtkSmartPointer<vtkPropPicker>::New();
        picker->Pick(clickPos[0], clickPos[1], 0, this->GetDefaultRenderer());

        double* pos = picker->GetPickPosition();
        std::cout << "Pick position (world coordinates) is: "
            << pos[0] << " " << pos[1]
            << " " << pos[2] << std::endl;

        std::cout << "Picked actor: " << picker->GetActor() << std::endl;
        if (picker->GetActor())
        {
            if (0 < QString(picker->GetActor()->GetObjectName().c_str()).indexOf("_point_", 0))
            {
                m_pSelectActor = picker->GetActor();
                m_bStatus = true;
                return;
            }

        }
        //this->GetInteractor()->GetRenderWindow()->GetRenderers()->GetDefaultRenderer()->AddActor(actor);
        //this->GetDefaultRenderer()->AddActor(actor);
        // Forward events
        vtkInteractorStyleTrackballCamera::OnLeftButtonDown();
    }
    virtual void OnMouseMove()
    {
        if (m_pSelectActor == nullptr)
        {
            vtkInteractorStyleTrackballCamera::OnMouseMove();
            return;
        }

        vtkRenderWindowInteractor* rwi = this->Interactor;
        if (m_bStatus == true)
        {
            double* obj_center = m_pSelectActor->GetCenter();
            double disp_obj_center[3], new_pick_point[4];
            double old_pick_point[4], motion_vector[3];
            this->ComputeWorldToDisplay(obj_center[0], obj_center[1], obj_center[2],
                disp_obj_center);

            this->ComputeDisplayToWorld(rwi->GetEventPosition()[0],
                rwi->GetEventPosition()[1],
                disp_obj_center[2],
                new_pick_point);

            this->ComputeDisplayToWorld(rwi->GetLastEventPosition()[0],
                rwi->GetLastEventPosition()[1],
                disp_obj_center[2],
                old_pick_point);

            motion_vector[0] = new_pick_point[0] - old_pick_point[0];
            motion_vector[1] = new_pick_point[1] - old_pick_point[1];
            motion_vector[2] = new_pick_point[2] - old_pick_point[2];
            if (m_pSelectActor->GetUserMatrix() != NULL)
            {
                vtkTransform* t = vtkTransform::New();
                t->PostMultiply();
                t->SetMatrix(m_pSelectActor->GetUserMatrix());
                t->Translate(motion_vector[0], motion_vector[1], motion_vector[2]);
                m_pSelectActor->GetUserMatrix()->DeepCopy(t->GetMatrix());
                t->Delete();
            }
            else
            {
                double pos[3];
                m_pSelectActor->GetPosition(pos);

                //在当前位置增加偏移量
                m_pSelectActor->AddPosition(motion_vector[0],
                    motion_vector[1],
                    motion_vector[2]);

                QString str = QString(m_pSelectActor->GetObjectName().c_str());
                QStringList strList = str.split("_");
                string line = strList[0].toStdString() + "_" + strList[1].toStdString();

                m_pSelectActor->Modified();


                m_pSelectActor->GetPosition(pos);

                if (drawPoint != nullptr)
                {
                    drawPoint->ChangeLinePos(line, strList[3].toInt(), pos);
                }
            }
            rwi->Render();
        }
        vtkInteractorStyleTrackballCamera::OnMouseMove();
    }
    virtual void OnLeftButtonUp()
    {
        m_bStatus = false;
        vtkInteractorStyleTrackballCamera::OnLeftButtonUp();
    }
    vtkMyMouseCommandDrawPoint* drawPoint;
private:
    vtkSmartPointer<vtkActor> m_pSelectActor = nullptr;

    bool m_bStatus = false;
};

#endif