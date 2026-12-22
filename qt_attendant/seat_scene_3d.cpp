#include "seat_scene_3d.hpp"
#include <Qt3DCore/QAttribute>
#include <Qt3DCore/QBuffer>
#include <Qt3DCore/QGeometry>
#include <Qt3DCore/QTransform>
#include <Qt3DExtras/Qt3DWindow>
#include <Qt3DExtras/QPhongMaterial>
#include <Qt3DExtras/QCylinderMesh>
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
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QHash>
#include <algorithm>
#include <cmath>
#include <cstring>

// Explicitly reference the resource initializer: this renderer is a static library.
static void initializeCadSeatResource() {Q_INIT_RESOURCE(attendant_cad_seat);}

namespace attendant {
namespace {
constexpr float arrowShaftRadius=.7f*1.18f*.055f;
constexpr float arrowHeadLength=.7f*1.18f*.30f;
constexpr float arrowHeadRadius=.7f*1.18f*.15f;
const QColor arrowRed("#e60808");
const QJsonObject &cadSeatDocument() {
    static const QJsonObject document=[] {
        initializeCadSeatResource();
        QFile file(":/attendant/bgm-seat.json");
        if(!file.open(QIODevice::ReadOnly))qFatal("Embedded FreeCAD seat is missing");
        const auto data=QJsonDocument::fromJson(file.readAll()).object();
        if(data.value("version").toInt()!=1||data.value("parts").toArray().size()!=15)
            qFatal("Invalid embedded FreeCAD seat");
        return data;
    }();
    return document;
}
QVector3D vector(const QJsonValue &value) {
    const auto a=value.toArray();return {float(a[0].toDouble()),float(a[1].toDouble()),float(a[2].toDouble())};
}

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
Qt3DRender::QGeometryRenderer *flatArrowHead(QEntity *entity) {
    // One triangular prism gives each arrow a single, unambiguous tip.
    const float thickness=arrowShaftRadius,width=arrowHeadRadius,length=arrowHeadLength;
    const QVector3D points[]={{thickness,length/2,0},{thickness,-length/2,width},{thickness,-length/2,-width},
                             {-thickness,length/2,0},{-thickness,-length/2,width},{-thickness,-length/2,-width}};
    const int faces[][3]={{0,1,2},{3,5,4},{0,3,4},{0,4,1},{1,4,5},{1,5,2},{2,5,3},{2,3,0}};
    QVector<float> vertices;
    for(const auto &face:faces) {
        const auto normal=QVector3D::crossProduct(points[face[1]]-points[face[0]],points[face[2]]-points[face[0]]).normalized();
        for(int index:face){const auto &p=points[index];vertices<<p.x()<<p.y()<<p.z()<<normal.x()<<normal.y()<<normal.z();}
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
void SeatModel3D::arrow(const QString &name,const QVector3D &position,const QVector3D &direction,unsigned mask,const QString &role,float size) {
    auto *entity=new QEntity(this);entity->setObjectName(name);
    entity->setProperty("shaftRadius",arrowShaftRadius);entity->setProperty("headLength",arrowHeadLength);
    entity->setProperty("headRadius",arrowHeadRadius);
    auto *pose=transform(entity,position);pose->setRotation(QQuaternion::rotationTo(QVector3D(0,1,0),direction));
    size*=1.18f;
    Qt3DExtras::QPhongMaterial *color=nullptr;
    for(int sign:{-1,1}) {
        // Two independent one-way arrows; the inner shaft ends leave a
        // visible gap of 28% of the enlarged symbol size.
        auto *shaft=new QEntity(entity);auto *cylinder=new Qt3DExtras::QCylinderMesh(shaft);
        cylinder->setRadius(arrowShaftRadius);cylinder->setLength(size*0.22f);cylinder->setRings(2);cylinder->setSlices(12);
        shaft->addComponent(cylinder);transform(shaft,{0,sign*size*0.25f,0});
        auto *shaftColor=material(shaft,arrowRed);shaftColor->setAmbient(arrowRed.darker(150));shaftColor->setSpecular(Qt::black);
        if(!color)color=shaftColor;
        auto *tip=new QEntity(entity);tip->setObjectName(sign>0?"straightTipPositive":"straightTipNegative");
        tip->addComponent(flatArrowHead(tip));
        auto *pose=transform(tip,QVector3D(0,sign*(size*.30f+arrowHeadLength/2),0));
        if(sign<0)pose->setRotationX(180);
        auto *tipColor=material(tip,arrowRed);tipColor->setAmbient(arrowRed.darker(150));tipColor->setSpecular(Qt::black);
    }
    parts_.append({entity,color,mask,role,arrowRed,arrowRed});
}
void SeatModel3D::curvedArrow(const QString &name,const QVector3D &centre,float radius,float middleDegrees,
                             float halfSpanDegrees,unsigned mask,const QString &role,bool zeroBack,bool continuousClockwise) {
    const float tipLength=arrowHeadLength,shaftRadius=arrowShaftRadius;
    auto *entity=new QEntity(this);entity->setObjectName(name);
    auto *pose=transform(entity,centre);
    if(zeroBack)pose->setRotation(QQuaternion::fromAxisAndAngle(0,1,0,180));
    entity->setProperty("zeroDirection",zeroBack?QVector3D(0,0,-1):QVector3D(0,0,1));
    entity->setProperty("shaftRadius",arrowShaftRadius);entity->setProperty("headLength",arrowHeadLength);
    entity->setProperty("headRadius",arrowHeadRadius);
    entity->setProperty("curved",true);entity->setProperty("arcRadius",radius);
    const float sweepDegrees=continuousClockwise?halfSpanDegrees*2-360:halfSpanDegrees*2;
    entity->setProperty("middleDegrees",middleDegrees);entity->setProperty("arcSpanDegrees",std::abs(sweepDegrees));
    entity->setProperty("sweepDegrees",sweepDegrees);
    entity->setProperty("singleDirection",false);entity->setProperty("rotationDirection","bidirectional");entity->setProperty("startDegrees",middleDegrees-halfSpanDegrees);
    entity->setProperty("endDegrees",middleDegrees+halfSpanDegrees);
    const float middle=middleDegrees*float(M_PI)/180;
    const auto point=[radius](float angle){return QVector3D(0,radius*std::sin(angle),radius*std::cos(angle));};
    Qt3DExtras::QPhongMaterial *color=nullptr;
    const auto addShaft=[&](Qt3DCore::QEntity *parent,float start,float end,int segments) {
        for(int i=0;i<segments;++i) {
            const auto from=point(start+(end-start)*i/segments),to=point(start+(end-start)*(i+1)/segments);
            auto *shaft=new QEntity(parent);auto *mesh=new Qt3DExtras::QCylinderMesh(shaft);
            mesh->setRadius(shaftRadius);mesh->setLength((to-from).length()+.004f);mesh->setRings(2);mesh->setSlices(12);shaft->addComponent(mesh);
            auto *pose=transform(shaft,(from+to)/2);pose->setRotation(QQuaternion::rotationTo({0,1,0},(to-from).normalized()));
            auto *surface=material(shaft,arrowRed);surface->setAmbient(arrowRed.darker(150));surface->setSpecular(Qt::black);
            if(!color)color=surface;
        }
    };
    const auto addTip=[&](Qt3DCore::QEntity *parent,float angle,int travelSign,int sign) {
        const QVector3D direction=travelSign*QVector3D(0,std::cos(angle),-std::sin(angle));
        auto *tip=new QEntity(parent);tip->setObjectName(sign>0?"curvedTipPositive":"curvedTipNegative");
        tip->setProperty("motionDirection",direction);tip->addComponent(flatArrowHead(tip));
        auto *pose=transform(tip,point(angle)-direction*tipLength/2);pose->setRotation(QQuaternion::rotationTo({0,1,0},direction));
        auto *surface=material(tip,arrowRed);surface->setAmbient(arrowRed.darker(150));surface->setSpecular(Qt::black);
    };
    const float radians=float(M_PI)/180;
    const float tipAngle=tipLength/radius;
    if(continuousClockwise) {
        const float start=middle-halfSpanDegrees*radians;
        const float end=start+sweepDegrees*radians;
        const float midpoint=(start+end)/2;
        auto *down=new QEntity(entity);
        down->setObjectName("legrestDownArrowHalf");
        addShaft(down,start-tipAngle,midpoint,32);
        addShaft(entity,midpoint,end+tipAngle,32);
        addTip(down,start,1,-1);
        addTip(entity,end,-1,1);
    } else {
        for(int sign:{-1,1}) {
            const float end=middle+sign*halfSpanDegrees*radians;
            addShaft(entity,middle+sign*7*radians,end-sign*tipAngle,16);
            addTip(entity,end,sign,sign);
        }
    }
    parts_.append({entity,color,mask,role,arrowRed,arrowRed});
}
SeatModel3D::SeatModel3D(Qt3DCore::QNode *parent):QEntity(parent) {
    setObjectName("seatModel3D");
    const auto &cad=cadSeatDocument();
    setProperty("geometrySource",cad.value("source").toString());
    setProperty("geometrySourceSha256",cad.value("sourceSha256").toString());
    setProperty("cadBodyCount",cad.value("parts").toArray().size());
    QHash<QString,QEntity *> groups;
    const auto applyPose=[](QEntity *entity,const QJsonObject &part) {
        auto *pose=transform(entity,vector(part.value("position")));
        const auto q=part.value("rotation").toArray();
        pose->setRotation(QQuaternion(float(q[0].toDouble()),float(q[1].toDouble()),
                                     float(q[2].toDouble()),float(q[3].toDouble())).normalized());
    };
    for(const auto &value:cad.value("groups").toArray()) {
        const auto group=value.toObject();const auto parent=group.value("parent").toString();
        auto *entity=new QEntity(parent.isEmpty()?this:groups.value(parent));
        entity->setObjectName(group.value("name").toString());applyPose(entity,group);
        groups.insert(entity->objectName(),entity);
    }
    for(const auto &value:cad.value("parts").toArray()) {
        const auto part=value.toObject();
        auto *entity=new QEntity(groups.value(part.value("parent").toString()));
        entity->setObjectName(part.value("name").toString());
        entity->setProperty("cadBody",part.value("cadName").toString());applyPose(entity,part);
        const auto data=part.value("vertices").toArray();
        if(data.isEmpty()||data.size()%18)qFatal("Invalid FreeCAD mesh triangle data");
        QVector<float> vertices;vertices.reserve(data.size());
        for(const auto &v:data)vertices.append(float(v.toDouble()));
        float front=vertices[2],rear=vertices[2],top=vertices[1],bottom=vertices[1],halfWidth=0;
        for(qsizetype i=0;i<vertices.size();i+=6) {
            halfWidth=std::max(halfWidth,std::abs(vertices[i]));
            front=std::max(front,vertices[i+2]);rear=std::min(rear,vertices[i+2]);top=std::max(top,vertices[i+1]);bottom=std::min(bottom,vertices[i+1]);
        }
        entity->setProperty("frontEdge",front);entity->setProperty("rearEdge",rear);entity->setProperty("topEdge",top);entity->setProperty("bottomEdge",bottom);entity->setProperty("halfWidth",halfWidth);
        entity->addComponent(triangleMesh(entity,vertices));
        const QColor gray(part.value("gray").toString()),gold(part.value("gold").toString());
        auto *surface=material(entity,gray);
        if(part.value("seam").toBool())surface->setSpecular(Qt::black);
        parts_.append({entity,surface,unsigned(part.value("mask").toInt()),part.value("role").toString(),gray,gold});
    }
    const auto anchors=cad.value("anchors").toObject();
    const auto seatPosition=vector(anchors.value("seatPosition"));
    for(const auto &side:{QString("left"),QString("right")}) {
        const auto position=groups.value(side+"FootPivot")->componentsOfType<QTransform>().first()->translation();
        const unsigned mask=side=="left"?16:8;
        auto *plate=findChild<QEntity *>(side+"Footplate");
        const auto local=plate->componentsOfType<QTransform>().first()->translation();
        const float rear=plate->property("rearEdge").toFloat(),front=plate->property("frontEdge").toFloat();
        curvedArrow(side+"FootArrow",position+local+QVector3D(0,plate->property("topEdge").toFloat()+.08f,rear),
                    front-rear,45,45,mask,"foot");
    }
    arrow("legLengthArrow",{seatPosition.x(),.9f,.85f},{0,1,0},8,"length",.6f);
    arrow("liftArrow",{seatPosition.x(),float(anchors.value("seatTop").toDouble())+.6f,seatPosition.z()},{0,1,0},32,{},.7f);
    auto *back=findChild<QEntity *>("backrest");
    const auto *backPose=groups.value("backrestPivot")->componentsOfType<QTransform>().first();
    const auto backLocal=back->componentsOfType<QTransform>().first()->translation();
    const auto backAxis=backPose->translation()+backPose->rotation().rotatedVector(backLocal+QVector3D(0,back->property("bottomEdge").toFloat(),0));
    const float backHeight=back->property("topEdge").toFloat()-back->property("bottomEdge").toFloat();
    const float backHalfWidth=back->property("halfWidth").toFloat();
    curvedArrow("reclineArrow",backAxis+QVector3D(backHalfWidth+.25f,0,0),backHeight/2,55,55,1,"recline",true);
    auto *seat=findChild<QEntity *>("seat");
    auto *support=findChild<QEntity *>("leftLegSupport"),*extension=findChild<QEntity *>("leftLegExtension");
    const auto supportPosition=support->componentsOfType<QTransform>().first()->translation();
    const auto extensionPosition=extension->componentsOfType<QTransform>().first()->translation();
    const float upper=supportPosition.y()+support->property("topEdge").toFloat();
    const float lower=extensionPosition.y()+extension->property("bottomEdge").toFloat();
    curvedArrow("legrestArrow",{seatPosition.x(),upper,supportPosition.z()},
                (upper-lower)/2,45,135,24,"legrestMotion",true,true);
    const float rear=seat->property("rearEdge").toFloat(),front=seat->property("frontEdge").toFloat();
    curvedArrow("tiltArrow",{seatPosition.x(),float(anchors.value("seatTop").toDouble())+.12f,seatPosition.z()+rear},
                front-rear,45,45,2,{});
    setDisplay(0,SeatAxis::Unknown);
}
void SeatModel3D::setDisplay(unsigned mask,SeatAxis axis,bool legrestDownVisible) {
    if(mask>63)mask=0;
    if(mask==mask_&&axis==axis_&&legrestDownVisible==legrestDownVisible_)return;
    mask_=mask;axis_=axis;legrestDownVisible_=legrestDownVisible;
    if(auto *down=findChild<QEntity *>("legrestDownArrowHalf"))down->setEnabled(axis!=SeatAxis::Legrest||legrestDownVisible);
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
    auto *camera=window_->camera();camera->setPosition({viewDistance*std::sin(yaw),4.0f,.15f+viewDistance*std::cos(yaw)});camera->setViewCenter({0,1.85f,.15f});camera->setUpVector({0,1,0});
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
        window_->camera()->lens()->setPerspectiveProjection(36,float(seatRect.width())/qMax(1,seatRect.height()),.1f,100);
    }
}
void SeatScene3D::setDisplay(unsigned mask,SeatAxis axis,bool legrestDownVisible){model_->setDisplay(mask,axis,legrestDownVisible);}
void SeatScene3D::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    if(!guiMode_)window_->camera()->lens()->setPerspectiveProjection(36,float(width())/qMax(1,height()),.1f,100);
}
Qt3DRender::QRenderCaptureReply *SeatScene3D::requestCapture(){return capture_->requestCapture();}
}
