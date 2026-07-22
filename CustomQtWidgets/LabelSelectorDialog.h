#pragma once
#include <QDialog>
#include <QStringList>
#include <QMap>
#include "customqtwidgets_global.h"

class QButtonGroup;
class QTextEdit;
class QPushButton;
class QGridLayout;
class QLabel;
class QScrollArea;
class QAbstractButton;

class CUSTOMQTWIDGETS_EXPORT LabelSelectorDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LabelSelectorDialog(QWidget* parent = nullptr);
    ~LabelSelectorDialog();

    void setSelectedLabels(const QString& commaSeparatedLabels);
    QString getSelectedLabels() const;
    void loadLabelsFromFile();
    void saveLabelsToFile();

signals:
    void labelsConfirmed(const QString& selectedLabels);

private slots:
    void onAddTagClicked();
    void onDeleteTagClicked();
    void onConfirmClicked();
    void onResultEditChanged();

private:
    void setupUI();
    void refreshTagDisplay();
    void createTagButton(const QString& text, bool checked);
    void clearTagButtons();
    void applyTagButtonStyle(QAbstractButton* btn, bool checked);
    void syncResultEditFromTags();

    QStringList m_allLabels;
    QMap<int, QString> m_tagMap;
    QMap<int, bool> m_selectedMap;
    int m_nextButtonId;
    bool m_isUpdating = false;

    QButtonGroup* m_tagButtonGroup;
    QGridLayout* m_tagsGridLayout;
    QWidget* m_tagsContainer;
    QScrollArea* m_scrollArea;
    QTextEdit* m_resultEdit;
    QPushButton* m_addTagBtn;
    QPushButton* m_deleteTagBtn;
    QPushButton* m_confirmBtn;
};