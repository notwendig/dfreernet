#include "seat_scene_3d.hpp"
#include <Qt3DCore/QAttribute>
#include <Qt3DCore/QBuffer>
#include <Qt3DCore/QGeometry>
#include <Qt3DCore/QTransform>
#include <Qt3DExtras/Qt3DWindow>
#include <Qt3DExtras/QPhongMaterial>
#include <Qt3DExtras/QCylinderMesh>
#include <Qt3DExtras/QConeMesh>
#include <Qt3DExtras/QPlaneMesh>
#include <Qt3DExtras/QTextureMaterial>
#include <Qt3DRender/QPaintedTextureImage>
#include <Qt3DRender/QTexture>
#include <Qt3DRender/QLayer>
#include <Qt3DRender/QLayerFilter>
#include <Qt3DRender/QGeometryRenderer>
#include <Qt3DRender/QCamera>
#include <Qt3DRender/QCameraLens>
#include <Qt3DRender/QPointLight>
#include <Qt3DRender/QRenderSettings>
#include <Qt3DRender/QRenderSurfaceSelector>
#include <Qt3DRender/QViewport>
#include <Qt3DRender/QClearBuffers>
#include <Qt3DRender/QCameraSelector>
#include <Qt3DRender/QTechniqueFilter>
#include <Qt3DRender/QFilterKey>
#include <Qt3DRender/QRenderCapture>
#include <Qt3DRender/QRenderStateSet>
#include <Qt3DRender/QDepthTest>
#include <Qt3DRender/QCullFace>
#include <Qt3DRender/QMultiSampleAntiAliasing>
#include <QVBoxLayout>
#include <QResizeEvent>
#include <QQuaternion>
#include <QSurfaceFormat>
#include <QGuiApplication>
#include <QPainter>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace attendant {
namespace {
class GuiTexture final : public Qt3DRender::QPaintedTextureImage {
public:
    explicit GuiTexture(Qt3DCore::QNode *parent):QPaintedTextureImage(parent) {}
    void setImage(const QImage &image) {
        if(image_==image)return;
        image_=image;setSize(image.size());update();
    }
protected:
    void paint(QPainter *painter) override {
        painter->setCompositionMode(QPainter::CompositionMode_Source);
        // The texture uses physical pixels; widget snapshots carry a DPR.
        painter->drawImage(QRect(QPoint(),size()),image_);
    }
private:
    QImage image_;
};
using Qt3DCore::QEntity;
using Qt3DCore::QTransform;
Qt3DExtras::Qt3DWindow *createWindow() {
    // Keep graphics API and renderer backend aligned (Qt 6 defaults to RHI).
    if(qEnvironmentVariableIsEmpty("QT3D_RENDERER"))qputenv("QT3D_RENDERER","opengl");
    auto *window=new Qt3DExtras::Qt3DWindow(nullptr,qEnvironmentVariable("QT3D_RENDERER")=="opengl"?
        Qt3DRender::API::OpenGL:Qt3DRender::API::RHI);
    auto format=window->format();format.setDepthBufferSize(24);format.setSamples(4);window->setFormat(format);
    return window;
}
Qt3DExtras::QPhongMaterial *material(QEntity *entity,const QColor &color) {
    auto *result=new Qt3DExtras::QPhongMaterial(entity);
    result->setDiffuse(color);result->setAmbient(color.darker(350));
    result->setSpecular(QColor("#242b32"));result->setShininess(28);
    entity->addComponent(result);return result;
}
QTransform *transform(QEntity *entity,const QVector3D &position) {
    auto *result=new QTransform(entity);result->setTranslation(position);entity->addComponent(result);return result;
}
QVector<float> samples(float half,float radius) {
    QVector<float> values;
    for(int i=0;i<=4;++i)values.append(-half+radius*(1-std::cos(float(i)*float(M_PI)/8)));
    for(int i=0;i<=4;++i)values.append(half-radius+radius*std::sin(float(i)*float(M_PI)/8));
    return values;
}
Qt3DRender::QGeometryRenderer *triangleMesh(QEntity *entity,const QVector<float> &vertices) {
    auto *geometry=new Qt3DCore::QGeometry(entity);
    auto *buffer=new Qt3DCore::QBuffer(geometry);
    buffer->setData(QByteArray(reinterpret_cast<const char *>(vertices.constData()),vertices.size()*int(sizeof(float))));
    for(int i=0;i<2;++i) {
        auto *attribute=new Qt3DCore::QAttribute(geometry);
        attribute->setName(i==0?Qt3DCore::QAttribute::defaultPositionAttributeName():Qt3DCore::QAttribute::defaultNormalAttributeName());
        attribute->setVertexBaseType(Qt3DCore::QAttribute::Float);attribute->setVertexSize(3);
        attribute->setAttributeType(Qt3DCore::QAttribute::VertexAttribute);attribute->setBuffer(buffer);
        attribute->setByteStride(6*sizeof(float));attribute->setByteOffset(i*3*sizeof(float));attribute->setCount(vertices.size()/6);
        geometry->addAttribute(attribute);
    }
    auto *mesh=new Qt3DRender::QGeometryRenderer(entity);mesh->setGeometry(geometry);
    mesh->setPrimitiveType(Qt3DRender::QGeometryRenderer::Triangles);mesh->setVertexCount(vertices.size()/6);return mesh;
}
Qt3DRender::QGeometryRenderer *curvedArrowHead(QEntity *entity,float length) {
    // One triangular prism gives each arrow a single, unambiguous tip.
    const QVector3D points[]={{.025f,length/2,0},{.025f,-length/2,.12f},{.025f,-length/2,-.12f},
                             {-.025f,length/2,0},{-.025f,-length/2,.12f},{-.025f,-length/2,-.12f}};
    const int faces[][3]={{0,1,2},{3,5,4},{0,3,4},{0,4,1},{1,4,5},{1,5,2},{2,5,3},{2,3,0}};
    QVector<float> vertices;
    for(const auto &face:faces) {
        const auto normal=QVector3D::crossProduct(points[face[1]]-points[face[0]],points[face[2]]-points[face[0]]).normalized();
        for(int index:face){const auto &p=points[index];vertices<<p.x()<<p.y()<<p.z()<<normal.x()<<normal.y()<<normal.z();}
    }
    return triangleMesh(entity,vertices);
}
Qt3DRender::QGeometryRenderer *roundedBox(QEntity *entity,const QVector3D &size) {
    // Rounded cuboid faces, actual depth and smooth shared edge normals.
    const QVector3D half=size/2;
    const float radius=std::min({half.x(),half.y(),half.z()})*0.65f;
    QVector<float> vertices;
    const auto vertex=[&](QVector3D p) {
        QVector3D inner;
        for(int i=0;i<3;++i)inner[i]=std::clamp(p[i],-half[i]+radius,half[i]-radius);
        const QVector3D normal=(p-inner).normalized();p=inner+radius*normal;
        vertices<<p.x()<<p.y()<<p.z()<<normal.x()<<normal.y()<<normal.z();
    };
    for(int axis=0;axis<3;++axis)for(int sign:{-1,1}) {
        const int u=(axis+1)%3,v=(axis+2)%3;
        const auto us=samples(half[u],radius),vs=samples(half[v],radius);
        for(int i=0;i<us.size()-1;++i)for(int j=0;j<vs.size()-1;++j) {
            QVector3D corners[4];
            for(int k=0;k<4;++k){corners[k][axis]=sign*half[axis];corners[k][u]=us[i+(k==1||k==2)];corners[k][v]=vs[j+(k>=2)];}
            if(sign>0){vertex(corners[0]);vertex(corners[1]);vertex(corners[2]);vertex(corners[0]);vertex(corners[2]);vertex(corners[3]);}
            else {vertex(corners[0]);vertex(corners[2]);vertex(corners[1]);vertex(corners[0]);vertex(corners[3]);vertex(corners[2]);}
        }
    }
    return triangleMesh(entity,vertices);
}
bool roleVisible(const QString &role,unsigned mask,SeatAxis axis) {
    const bool legs=axis==SeatAxis::Legrest||axis==SeatAxis::LegLength;
    if(role=="foot")return !legs&&!(mask&~24u);
    if(role=="legs")return legs;
    if(role=="legrestMotion")return axis==SeatAxis::Legrest;
    if(role=="length")return axis==SeatAxis::LegLength;
    if(role=="elevate")return axis==SeatAxis::Legrest;
    if(role=="recline")return mask==1;
    return true;
}
}
void SeatModel3D::box(const QString &name,const QVector3D &size,const QVector3D &position,unsigned mask,const QString &role,QEntity *parent,bool seam) {
    auto *entity=new QEntity(parent?parent:this);entity->setObjectName(name);
    entity->addComponent(roundedBox(entity,size));transform(entity,position);
    const QColor gray(seam?"#7b8b99":"#b5c3cf"),gold(name.endsWith("FootplateInset")?"#d9e52e":seam?"#a7b322":"#edf431");
    auto *surface=material(entity,gray);
    if(seam)surface->setSpecular(Qt::black);
    parts_.append({entity,surface,mask,role,gray,gold});
}
void SeatModel3D::arrow(const QString &name,const QVector3D &position,const QVector3D &direction,unsigned mask,const QString &role,float size) {
    auto *entity=new QEntity(this);entity->setObjectName(name);
    auto *pose=transform(entity,position);pose->setRotation(QQuaternion::rotationTo(QVector3D(0,1,0),direction));
    size*=1.18f;
    Qt3DExtras::QPhongMaterial *color=nullptr;
    for(int sign:{-1,1}) {
        // Two independent one-way arrows; the inner shaft ends leave a
        // visible gap of 28% of the enlarged symbol size.
        auto *shaft=new QEntity(entity);auto *cylinder=new Qt3DExtras::QCylinderMesh(shaft);
        cylinder->setRadius(size*0.055f);cylinder->setLength(size*0.22f);cylinder->setRings(2);cylinder->setSlices(12);
        shaft->addComponent(cylinder);transform(shaft,{0,sign*size*0.25f,0});
        auto *shaftColor=material(shaft,QColor("#edf431"));shaftColor->setAmbient(QColor("#c7cf24"));shaftColor->setSpecular(Qt::black);
        if(!color)color=shaftColor;
        auto *tip=new QEntity(entity);auto *cone=new Qt3DExtras::QConeMesh(tip);
        cone->setBottomRadius(size*0.15f);cone->setTopRadius(0);cone->setLength(size*0.3f);cone->setRings(2);cone->setSlices(16);
        tip->addComponent(cone);auto *pose=transform(tip,QVector3D(0,sign*size*0.45f,0));
        if(sign<0)pose->setRotationX(180);
        auto *tipColor=material(tip,QColor("#edf431"));tipColor->setAmbient(QColor("#c7cf24"));tipColor->setSpecular(Qt::black);
    }
    parts_.append({entity,color,mask,role,QColor("#edf431"),QColor("#edf431")});
}
void SeatModel3D::tiltArrow(const QVector3D &rearEdge,float seatDepth) {
    // Tilt rotates around the lateral axis at the rear seat edge. The two
    // curved arrows share that centre, with a gap between their inner ends.
    auto *entity=new QEntity(this);entity->setObjectName("tiltArrow");
    transform(entity,{-1.12f,rearEdge.y(),rearEdge.z()});
    // Trace the front edge's travel, outside the cushion silhouette. A small
    // arc beside the rear edge instead suggests the opposite end is moving.
    const float radius=seatDepth+.35f;
    constexpr float tipLength=.18f;
    const auto point=[radius](float angle){return QVector3D(0,radius*std::sin(angle),radius*std::cos(angle));};
    Qt3DExtras::QPhongMaterial *color=nullptr;
    for(int sign:{-1,1}) {
        const float start=sign*5*float(M_PI)/180,end=sign*25*float(M_PI)/180;
        const float shaftEnd=end-sign*tipLength/radius;
        for(int i=0;i<16;++i) {
            const auto from=point(start+(shaftEnd-start)*i/16),to=point(start+(shaftEnd-start)*(i+1)/16);
            auto *shaft=new QEntity(entity);auto *mesh=new Qt3DExtras::QCylinderMesh(shaft);
            mesh->setRadius(.027f);mesh->setLength((to-from).length()+.004f);mesh->setRings(2);mesh->setSlices(12);shaft->addComponent(mesh);
            auto *pose=transform(shaft,(from+to)/2);pose->setRotation(QQuaternion::rotationTo({0,1,0},(to-from).normalized()));
            auto *surface=material(shaft,QColor("#edf431"));surface->setAmbient(QColor("#c7cf24"));surface->setSpecular(Qt::black);
            if(!color)color=surface;
        }
        const QVector3D direction=sign*QVector3D(0,std::cos(end),-std::sin(end));
        auto *tip=new QEntity(entity);tip->addComponent(curvedArrowHead(tip,tipLength));
        auto *pose=transform(tip,point(end)-direction*tipLength/2);pose->setRotation(QQuaternion::rotationTo({0,1,0},direction));
        auto *surface=material(tip,QColor("#edf431"));surface->setAmbient(QColor("#c7cf24"));surface->setSpecular(Qt::black);
    }
    parts_.append({entity,color,2,{},QColor("#edf431"),QColor("#edf431")});
}
SeatModel3D::SeatModel3D(Qt3DCore::QNode *parent):QEntity(parent) {
    setObjectName("seatModel3D");
    const QVector3D seatSize(1.7f,.26f,1.35f),seatPosition(0,1.65f,0),backSize(1.5f,1.7f,.28f);
    box("seat",seatSize,seatPosition,4);
    for(float side:{-.36f,.36f})box("seatSeam",{.018f,.012f,1.1f},{side,1.785f,.04f},4,{},nullptr,true);
    auto *back=new QEntity(this);back->setObjectName("backrestPivot");
    const float angle=8*float(M_PI)/180;
    const float backHalfHeight=(backSize.y()*std::cos(angle)+backSize.z()*std::sin(angle))/2;
    // Keep both cushions on the same lateral centreline, separated even at
    // the lowest corner of the slightly reclined back cushion.
    const float rearZ=seatPosition.z()-seatSize.z()/2;
    const float backLowerFrontZ=(backSize.y()*std::sin(angle)+backSize.z()*std::cos(angle))/2;
    auto *backPose=transform(back,{seatPosition.x(),seatPosition.y()+seatSize.y()/2+.14f+backHalfHeight,rearZ-backLowerFrontZ});backPose->setRotationX(-8);
    box("backrest",backSize,{0,0,0},1,{},back);
    for(float side:{-.47f,.47f})box("backrestSeam",{.018f,1.25f,.014f},{side,.05f,.145f},1,{},back,true);
    box("backrestCrossSeam",{.92f,.018f,.014f},{0,-.05f,.145f},1,{},back,true);
    // Chair faces +Z. Both footplates share one geometry and orientation;
    // X is lateral separation, never a left/right swivel of the platforms.
    for(int side:{-1,1}) {
        const bool left=side>0;const QString prefix=left?"left":"right";const unsigned mask=left?16:8;
        box(prefix+"LegSupport",{.10f,.52f,.10f},{side*.43f,1.27f,.7f},mask,"elevate");
        box(prefix+"LegExtension",{.075f,.60f,.075f},{side*.43f,.73f,.7f},mask,"legs");
        auto *pivot=new QEntity(this);pivot->setObjectName(prefix+"FootPivot");transform(pivot,{side*.43f,.43f,.72f});
        box(prefix+"Footplate",{.70f,.085f,.72f},{0,0,.34f},mask,{},pivot);
        box(prefix+"FootplateInset",{.58f,.012f,.58f},{0,.049f,.34f},mask,{},pivot,true);
        arrow(prefix+"FootArrow",{side*.43f,-.07f,1.25f},{0,1,0},mask,"foot",.42f);
        arrow(prefix+"LegrestArrow",{side*.43f,-.07f,1.25f},{0,0,1},mask,"legrestMotion",.42f);
    }
    arrow("legLengthArrow",{-1.10f,.9f,.85f},{0,1,0},8,"length",.6f);
    arrow("liftArrow",{-1.70f,1.65f,0},{0,1,0},32,{},.7f);
    arrow("reclineArrow",{-1.10f,2.6f,-.35f},{0,0,1},1,"recline",.65f);
    tiltArrow(seatPosition-QVector3D(0,0,seatSize.z()/2),seatSize.z());
    setDisplay(0,SeatAxis::Unknown);
}
void SeatModel3D::setDisplay(unsigned mask,SeatAxis axis) {
    if(mask>63)mask=0;
    if(mask==mask_&&axis==axis_)return;
    mask_=mask;axis_=axis;
    for(const auto &part:parts_) {
        const bool selected=bool(mask&part.mask)&&roleVisible(part.role,mask,axis);
        if(part.entity->objectName().endsWith("Arrow"))part.entity->setEnabled(selected);
        else {
            const auto color=selected?part.gold:part.gray;
            part.material->setDiffuse(color);part.material->setAmbient(color.darker(350));
        }
    }
}
SeatScene3D::SeatScene3D(QWidget *parent):QWidget(parent),window_(createWindow()),model_(new SeatModel3D) {
    setObjectName("seatScene3D");setFocusPolicy(Qt::NoFocus);
    window_->setFlags(Qt::FramelessWindowHint|Qt::WindowDoesNotAcceptFocus|Qt::WindowTransparentForInput);
    auto *container=QWidget::createWindowContainer(window_,this);container->setFocusPolicy(Qt::NoFocus);
    auto *layout=new QVBoxLayout(this);layout->setContentsMargins(0,0,0,0);layout->addWidget(container);
    constexpr float yaw=40*float(M_PI)/180,viewDistance=7.67f;
    auto *camera=window_->camera();camera->setPosition({viewDistance*std::sin(yaw),4.0f,.15f+viewDistance*std::cos(yaw)});camera->setViewCenter({0,1.62f,.15f});camera->setUpVector({0,1,0});
    auto *surface=new Qt3DRender::QRenderSurfaceSelector;surface->setSurface(window_);
    auto *viewport=new Qt3DRender::QViewport(surface);viewport->setNormalizedRect({0,0,1,1});
    auto *clear=new Qt3DRender::QClearBuffers(viewport);clear->setBuffers(Qt3DRender::QClearBuffers::ColorDepthBuffer);clear->setClearColor(QColor("#101b27"));
    seatViewport_=new Qt3DRender::QViewport(clear);
    auto *selector=new Qt3DRender::QCameraSelector(seatViewport_);selector->setCamera(camera);seatCamera_=selector;
    auto *filter=new Qt3DRender::QTechniqueFilter(selector);auto *key=new Qt3DRender::QFilterKey(filter);
    key->setName("renderingStyle");key->setValue("forward");filter->addMatch(key);
    auto *states=new Qt3DRender::QRenderStateSet(filter);
    auto *depth=new Qt3DRender::QDepthTest(states);depth->setDepthFunction(Qt3DRender::QDepthTest::Less);states->addRenderState(depth);
    auto *cull=new Qt3DRender::QCullFace(states);cull->setMode(Qt3DRender::QCullFace::Back);states->addRenderState(cull);
    states->addRenderState(new Qt3DRender::QMultiSampleAntiAliasing(states));
    capture_=new Qt3DRender::QRenderCapture(states);window_->setActiveFrameGraph(surface);
    window_->renderSettings()->setRenderPolicy(Qt3DRender::QRenderSettings::OnDemand);
    for(const auto &position:{QVector3D(4,7,5),QVector3D(-4,3,2)}) {
        auto *lightEntity=new QEntity(model_);auto *light=new Qt3DRender::QPointLight(lightEntity);
        light->setColor(Qt::white);light->setIntensity(position.y()>5?0.55f:0.25f);lightEntity->addComponent(light);transform(lightEntity,position);
    }
    auto *root=new QEntity;model_->setParent(root);window_->setRootEntity(root);
}
bool SeatScene3D::guiEnabled() {
    const auto platform=QGuiApplication::platformName(),preference=qEnvironmentVariable("RNET_GUI3D");
    return preference=="1"||(preference!="0"&&qEnvironmentVariable("RNET_SEAT3D")!="0"&&platform!="offscreen"&&platform!="minimal");
}
void SeatScene3D::setGuiSurface(const QImage &image,const QRect &seatRect) {
    if(image.isNull())return;
    if(!guiMode_) {
        guiMode_=true;
        auto *root=model_->parentEntity();
        auto *seatLayer=new Qt3DRender::QLayer(root);seatLayer->setRecursive(true);model_->addComponent(seatLayer);
        auto *seatFilter=new Qt3DRender::QLayerFilter(seatViewport_);seatFilter->addLayer(seatLayer);seatCamera_->setParent(seatFilter);
        auto *gui=new QEntity(root);gui->setObjectName("completeGuiSurface");
        auto *guiLayer=new Qt3DRender::QLayer(root);gui->addComponent(guiLayer);
        auto *plane=new Qt3DExtras::QPlaneMesh(gui);plane->setWidth(2);plane->setHeight(2);gui->addComponent(plane);
        auto *pose=transform(gui,{});pose->setRotationX(90);
        auto *texture=new Qt3DRender::QTexture2D(gui);texture->setGenerateMipMaps(false);
        texture->setMinificationFilter(Qt3DRender::QAbstractTexture::Linear);texture->setMagnificationFilter(Qt3DRender::QAbstractTexture::Linear);
        guiTexture_=new GuiTexture(texture);texture->addTextureImage(guiTexture_);
        auto *surfaceMaterial=new Qt3DExtras::QTextureMaterial(gui);surfaceMaterial->setTexture(texture);surfaceMaterial->setAlphaBlendingEnabled(true);gui->addComponent(surfaceMaterial);
        auto *camera=new Qt3DRender::QCamera(root);camera->setPosition({0,0,1});camera->setViewCenter({0,0,0});camera->lens()->setOrthographicProjection(-1,1,-1,1,.1f,10);
        auto *viewport=new Qt3DRender::QViewport(window_->activeFrameGraph());
        auto *clear=new Qt3DRender::QClearBuffers(viewport);clear->setBuffers(Qt3DRender::QClearBuffers::DepthBuffer);
        auto *selector=new Qt3DRender::QCameraSelector(clear);selector->setCamera(camera);
        auto *filter=new Qt3DRender::QLayerFilter(selector);filter->addLayer(guiLayer);
        // Capture after both passes so exports include the entire interface.
        capture_=new Qt3DRender::QRenderCapture(filter);
    }
    static_cast<GuiTexture *>(guiTexture_)->setImage(image);
    const bool visible=!seatRect.isEmpty();model_->setEnabled(visible);
    if(visible) {
        seatViewport_->setNormalizedRect(QRectF(double(seatRect.x())/width(),double(seatRect.y())/height(),double(seatRect.width())/width(),double(seatRect.height())/height()));
        window_->camera()->lens()->setPerspectiveProjection(32,float(seatRect.width())/qMax(1,seatRect.height()),.1f,100);
    }
}
void SeatScene3D::setDisplay(unsigned mask,SeatAxis axis){model_->setDisplay(mask,axis);}
void SeatScene3D::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    if(!guiMode_)window_->camera()->lens()->setPerspectiveProjection(32,float(width())/qMax(1,height()),.1f,100);
}
Qt3DRender::QRenderCaptureReply *SeatScene3D::requestCapture(){return capture_->requestCapture();}
}
