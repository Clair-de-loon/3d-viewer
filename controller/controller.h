#pragma once
#include "QObject"
#include "facade/facade.h"

namespace s21 {
    class Controller : public QObject {
    Q_OBJECT
    
    public:
    explicit Controller(Facade *facade, QObject *parent = nullptr);
    void AttachDrawer(std::unique_ptr<SceneDrawerBase> drawer);

    public slots:
    void OnLoadModel(const QString &path);
    void OnMove(double x, double y, double z);
    void OnRotate(double x, double y, double z);
    void OnScale(double x, double y, double z);
    
    signals:
    void ModelLoaded(const QString &filename, std::size_t vertexCount, std::size_t edgeCount);
    void ErrorOccurred(const QString &message);
    
    private:
    Facade *_facade;
    NormalizationParameters _norm;
    };

}