#ifndef BRANDMARK_H
#define BRANDMARK_H

#include <QWidget>

class BrandMark : public QWidget
{
    Q_OBJECT

public:
    explicit BrandMark(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};

#endif
