#include <QFileInfo>
#include "controller.h"

namespace s21 {

    Controller::Controller(Facade *facade, QObject *parent) : QObject(parent), _facade(facade), _norm{-1.0f, 1.0f, 0.0f, 0.0f} {}

    void Controller::AttachDrawer(std::unique_ptr<SceneDrawerBase> drawer){
        if(_facade) _facade->SetSceneDrawer(std::move(drawer));
 }

 void Controller::OnLoadModel(const QString &path) {
    if(!_facade) return;
    auto res = _facade->LoadScene(path.toStdString());
    if(!res.IsSuccess()) {
        emit ErrorOccurred(QString::fromStdString(res.GetErrorMessage()));
        return;
    }
    emit ModelLoaded(QFileInfo(path).fileName() , _facade->GetVertexCount(), _facade->GetEdgesCount());
 }
void Controller::OnMove(double x, double y, double z) {
    if(!_facade) return;
        auto res = _facade->MoveScene(static_cast<float>(x),static_cast<float>(y),static_cast<float>(z));
        if(!res.IsSuccess()) emit ErrorOccurred(QString::fromStdString(res.GetErrorMessage()));
}

void Controller::OnScale(double x, double y, double z) {
    if(!_facade) return;
        auto res = _facade->ScaleScene(static_cast<float>(x),static_cast<float>(y),static_cast<float>(z));
        if(!res.IsSuccess()) emit ErrorOccurred(QString::fromStdString(res.GetErrorMessage()));
}

void Controller::OnRotate(double x, double y, double z) {
    if(!_facade) return;
        //need rotate model not scene
        auto res = _facade->RotateScene(static_cast<float>(x),static_cast<float>(y),static_cast<float>(z));
        if(!res.IsSuccess()) emit ErrorOccurred(QString::fromStdString(res.GetErrorMessage()));
}




}