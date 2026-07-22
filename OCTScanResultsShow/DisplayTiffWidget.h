#pragma once

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class DisplayTiffWidget; };
QT_END_NAMESPACE

class QGraphicsView;
class QGraphicsScene;

class DisplayTiffWidget : public QWidget
{
	Q_OBJECT

public:
	DisplayTiffWidget(QWidget *parent = nullptr);
	~DisplayTiffWidget();


signals:
	void signalTiffPMClicked(const int& index);

public:
	void SetCheckBoxIndex(const int& index);

	void ShowTiffPixmap(const QString& path);

	void ShowTiffPixmapAsync(const QString& path);

	void SetScaledPixmap(const QPixmap& pixmap);

	int GetCheckBoxStatusIndex();
	void clear();
	void SetSelected(bool selected);
	void SetCheckBoxChecked(bool checked);

private slots:
	void slotTiffShowViewClicked();

private:
	Ui::DisplayTiffWidget *ui;

	QGraphicsScene* p_Scene;

	QString m_imagePath;
};
