/****************************************************************************
** Meta object code from reading C++ file 'appcontroller.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.11.1)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../appcontroller.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'appcontroller.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.11.1. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {
struct qt_meta_tag_ZN13AppControllerE_t {};
} // unnamed namespace

template <> constexpr inline auto AppController::qt_create_metaobjectdata<qt_meta_tag_ZN13AppControllerE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "AppController",
        "currentTimeChanged",
        "",
        "telemetryChanged",
        "adviceChanged",
        "autoModeChanged",
        "portNamesChanged",
        "selectedPortNameChanged",
        "baudRateChanged",
        "connectionStateChanged",
        "mockEnabledChanged",
        "serialLogChanged",
        "historyChanged",
        "videoStateChanged",
        "refreshPorts",
        "connectSerial",
        "disconnectSerial",
        "toggleAutoMode",
        "toggleControl",
        "row",
        "clearSerialLog",
        "restartUdpListener",
        "currentTime",
        "location",
        "weather",
        "weatherType",
        "temperature",
        "humidity",
        "light",
        "soil",
        "co2",
        "temperatureValid",
        "humidityValid",
        "lightValid",
        "soilValid",
        "co2Valid",
        "cropAdvice",
        "controlAdvice",
        "trendAdvice",
        "temperatureHistory",
        "QVariantList",
        "humidityHistory",
        "lightHistory",
        "soilHistory",
        "co2History",
        "historyCapacity",
        "autoMode",
        "modeLabel",
        "portNames",
        "selectedPortName",
        "baudRate",
        "connected",
        "mockEnabled",
        "connectionStatus",
        "serialLog",
        "cameraIp",
        "rtspUrl",
        "udpOnline",
        "udpStatus",
        "k230Status",
        "pestStatus",
        "witherStatus",
        "videoAdvice",
        "controlModel",
        "ControlModel*"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'currentTimeChanged'
        QtMocHelpers::SignalData<void()>(1, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'telemetryChanged'
        QtMocHelpers::SignalData<void()>(3, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'adviceChanged'
        QtMocHelpers::SignalData<void()>(4, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'autoModeChanged'
        QtMocHelpers::SignalData<void()>(5, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'portNamesChanged'
        QtMocHelpers::SignalData<void()>(6, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'selectedPortNameChanged'
        QtMocHelpers::SignalData<void()>(7, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'baudRateChanged'
        QtMocHelpers::SignalData<void()>(8, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'connectionStateChanged'
        QtMocHelpers::SignalData<void()>(9, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'mockEnabledChanged'
        QtMocHelpers::SignalData<void()>(10, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'serialLogChanged'
        QtMocHelpers::SignalData<void()>(11, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'historyChanged'
        QtMocHelpers::SignalData<void()>(12, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'videoStateChanged'
        QtMocHelpers::SignalData<void()>(13, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'refreshPorts'
        QtMocHelpers::MethodData<void()>(14, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'connectSerial'
        QtMocHelpers::MethodData<void()>(15, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'disconnectSerial'
        QtMocHelpers::MethodData<void()>(16, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'toggleAutoMode'
        QtMocHelpers::MethodData<void()>(17, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'toggleControl'
        QtMocHelpers::MethodData<void(int)>(18, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 19 },
        }}),
        // Method 'clearSerialLog'
        QtMocHelpers::MethodData<void()>(20, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'restartUdpListener'
        QtMocHelpers::MethodData<void()>(21, 2, QMC::AccessPublic, QMetaType::Void),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'currentTime'
        QtMocHelpers::PropertyData<QString>(22, QMetaType::QString, QMC::DefaultPropertyFlags, 0),
        // property 'location'
        QtMocHelpers::PropertyData<QString>(23, QMetaType::QString, QMC::DefaultPropertyFlags, 1),
        // property 'weather'
        QtMocHelpers::PropertyData<QString>(24, QMetaType::QString, QMC::DefaultPropertyFlags, 1),
        // property 'weatherType'
        QtMocHelpers::PropertyData<QString>(25, QMetaType::QString, QMC::DefaultPropertyFlags, 1),
        // property 'temperature'
        QtMocHelpers::PropertyData<int>(26, QMetaType::Int, QMC::DefaultPropertyFlags, 1),
        // property 'humidity'
        QtMocHelpers::PropertyData<int>(27, QMetaType::Int, QMC::DefaultPropertyFlags, 1),
        // property 'light'
        QtMocHelpers::PropertyData<int>(28, QMetaType::Int, QMC::DefaultPropertyFlags, 1),
        // property 'soil'
        QtMocHelpers::PropertyData<int>(29, QMetaType::Int, QMC::DefaultPropertyFlags, 1),
        // property 'co2'
        QtMocHelpers::PropertyData<int>(30, QMetaType::Int, QMC::DefaultPropertyFlags, 1),
        // property 'temperatureValid'
        QtMocHelpers::PropertyData<bool>(31, QMetaType::Bool, QMC::DefaultPropertyFlags, 1),
        // property 'humidityValid'
        QtMocHelpers::PropertyData<bool>(32, QMetaType::Bool, QMC::DefaultPropertyFlags, 1),
        // property 'lightValid'
        QtMocHelpers::PropertyData<bool>(33, QMetaType::Bool, QMC::DefaultPropertyFlags, 1),
        // property 'soilValid'
        QtMocHelpers::PropertyData<bool>(34, QMetaType::Bool, QMC::DefaultPropertyFlags, 1),
        // property 'co2Valid'
        QtMocHelpers::PropertyData<bool>(35, QMetaType::Bool, QMC::DefaultPropertyFlags, 1),
        // property 'cropAdvice'
        QtMocHelpers::PropertyData<QString>(36, QMetaType::QString, QMC::DefaultPropertyFlags, 2),
        // property 'controlAdvice'
        QtMocHelpers::PropertyData<QString>(37, QMetaType::QString, QMC::DefaultPropertyFlags, 2),
        // property 'trendAdvice'
        QtMocHelpers::PropertyData<QString>(38, QMetaType::QString, QMC::DefaultPropertyFlags, 2),
        // property 'temperatureHistory'
        QtMocHelpers::PropertyData<QVariantList>(39, 0x80000000 | 40, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 10),
        // property 'humidityHistory'
        QtMocHelpers::PropertyData<QVariantList>(41, 0x80000000 | 40, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 10),
        // property 'lightHistory'
        QtMocHelpers::PropertyData<QVariantList>(42, 0x80000000 | 40, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 10),
        // property 'soilHistory'
        QtMocHelpers::PropertyData<QVariantList>(43, 0x80000000 | 40, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 10),
        // property 'co2History'
        QtMocHelpers::PropertyData<QVariantList>(44, 0x80000000 | 40, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 10),
        // property 'historyCapacity'
        QtMocHelpers::PropertyData<int>(45, QMetaType::Int, QMC::DefaultPropertyFlags | QMC::Constant),
        // property 'autoMode'
        QtMocHelpers::PropertyData<bool>(46, QMetaType::Bool, QMC::DefaultPropertyFlags, 3),
        // property 'modeLabel'
        QtMocHelpers::PropertyData<QString>(47, QMetaType::QString, QMC::DefaultPropertyFlags, 3),
        // property 'portNames'
        QtMocHelpers::PropertyData<QStringList>(48, QMetaType::QStringList, QMC::DefaultPropertyFlags, 4),
        // property 'selectedPortName'
        QtMocHelpers::PropertyData<QString>(49, QMetaType::QString, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 5),
        // property 'baudRate'
        QtMocHelpers::PropertyData<int>(50, QMetaType::Int, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 6),
        // property 'connected'
        QtMocHelpers::PropertyData<bool>(51, QMetaType::Bool, QMC::DefaultPropertyFlags, 7),
        // property 'mockEnabled'
        QtMocHelpers::PropertyData<bool>(52, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 8),
        // property 'connectionStatus'
        QtMocHelpers::PropertyData<QString>(53, QMetaType::QString, QMC::DefaultPropertyFlags, 7),
        // property 'serialLog'
        QtMocHelpers::PropertyData<QString>(54, QMetaType::QString, QMC::DefaultPropertyFlags, 9),
        // property 'cameraIp'
        QtMocHelpers::PropertyData<QString>(55, QMetaType::QString, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 11),
        // property 'rtspUrl'
        QtMocHelpers::PropertyData<QString>(56, QMetaType::QString, QMC::DefaultPropertyFlags, 11),
        // property 'udpOnline'
        QtMocHelpers::PropertyData<bool>(57, QMetaType::Bool, QMC::DefaultPropertyFlags, 11),
        // property 'udpStatus'
        QtMocHelpers::PropertyData<QString>(58, QMetaType::QString, QMC::DefaultPropertyFlags, 11),
        // property 'k230Status'
        QtMocHelpers::PropertyData<QString>(59, QMetaType::QString, QMC::DefaultPropertyFlags, 11),
        // property 'pestStatus'
        QtMocHelpers::PropertyData<QString>(60, QMetaType::QString, QMC::DefaultPropertyFlags, 11),
        // property 'witherStatus'
        QtMocHelpers::PropertyData<QString>(61, QMetaType::QString, QMC::DefaultPropertyFlags, 11),
        // property 'videoAdvice'
        QtMocHelpers::PropertyData<QString>(62, QMetaType::QString, QMC::DefaultPropertyFlags, 11),
        // property 'controlModel'
        QtMocHelpers::PropertyData<ControlModel*>(63, 0x80000000 | 64, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Constant),
    };
    QtMocHelpers::UintData qt_enums {
    };
    return QtMocHelpers::metaObjectData<AppController, qt_meta_tag_ZN13AppControllerE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject AppController::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN13AppControllerE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN13AppControllerE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN13AppControllerE_t>.metaTypes,
    nullptr
} };

void AppController::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<AppController *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->currentTimeChanged(); break;
        case 1: _t->telemetryChanged(); break;
        case 2: _t->adviceChanged(); break;
        case 3: _t->autoModeChanged(); break;
        case 4: _t->portNamesChanged(); break;
        case 5: _t->selectedPortNameChanged(); break;
        case 6: _t->baudRateChanged(); break;
        case 7: _t->connectionStateChanged(); break;
        case 8: _t->mockEnabledChanged(); break;
        case 9: _t->serialLogChanged(); break;
        case 10: _t->historyChanged(); break;
        case 11: _t->videoStateChanged(); break;
        case 12: _t->refreshPorts(); break;
        case 13: _t->connectSerial(); break;
        case 14: _t->disconnectSerial(); break;
        case 15: _t->toggleAutoMode(); break;
        case 16: _t->toggleControl((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 17: _t->clearSerialLog(); break;
        case 18: _t->restartUdpListener(); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (AppController::*)()>(_a, &AppController::currentTimeChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (AppController::*)()>(_a, &AppController::telemetryChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (AppController::*)()>(_a, &AppController::adviceChanged, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (AppController::*)()>(_a, &AppController::autoModeChanged, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (AppController::*)()>(_a, &AppController::portNamesChanged, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (AppController::*)()>(_a, &AppController::selectedPortNameChanged, 5))
            return;
        if (QtMocHelpers::indexOfMethod<void (AppController::*)()>(_a, &AppController::baudRateChanged, 6))
            return;
        if (QtMocHelpers::indexOfMethod<void (AppController::*)()>(_a, &AppController::connectionStateChanged, 7))
            return;
        if (QtMocHelpers::indexOfMethod<void (AppController::*)()>(_a, &AppController::mockEnabledChanged, 8))
            return;
        if (QtMocHelpers::indexOfMethod<void (AppController::*)()>(_a, &AppController::serialLogChanged, 9))
            return;
        if (QtMocHelpers::indexOfMethod<void (AppController::*)()>(_a, &AppController::historyChanged, 10))
            return;
        if (QtMocHelpers::indexOfMethod<void (AppController::*)()>(_a, &AppController::videoStateChanged, 11))
            return;
    }
    if (_c == QMetaObject::RegisterPropertyMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 40:
            *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< ControlModel* >(); break;
        }
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<QString*>(_v) = _t->currentTime(); break;
        case 1: *reinterpret_cast<QString*>(_v) = _t->location(); break;
        case 2: *reinterpret_cast<QString*>(_v) = _t->weather(); break;
        case 3: *reinterpret_cast<QString*>(_v) = _t->weatherType(); break;
        case 4: *reinterpret_cast<int*>(_v) = _t->temperature(); break;
        case 5: *reinterpret_cast<int*>(_v) = _t->humidity(); break;
        case 6: *reinterpret_cast<int*>(_v) = _t->light(); break;
        case 7: *reinterpret_cast<int*>(_v) = _t->soil(); break;
        case 8: *reinterpret_cast<int*>(_v) = _t->co2(); break;
        case 9: *reinterpret_cast<bool*>(_v) = _t->temperatureValid(); break;
        case 10: *reinterpret_cast<bool*>(_v) = _t->humidityValid(); break;
        case 11: *reinterpret_cast<bool*>(_v) = _t->lightValid(); break;
        case 12: *reinterpret_cast<bool*>(_v) = _t->soilValid(); break;
        case 13: *reinterpret_cast<bool*>(_v) = _t->co2Valid(); break;
        case 14: *reinterpret_cast<QString*>(_v) = _t->cropAdvice(); break;
        case 15: *reinterpret_cast<QString*>(_v) = _t->controlAdvice(); break;
        case 16: *reinterpret_cast<QString*>(_v) = _t->trendAdvice(); break;
        case 17: *reinterpret_cast<QVariantList*>(_v) = _t->temperatureHistory(); break;
        case 18: *reinterpret_cast<QVariantList*>(_v) = _t->humidityHistory(); break;
        case 19: *reinterpret_cast<QVariantList*>(_v) = _t->lightHistory(); break;
        case 20: *reinterpret_cast<QVariantList*>(_v) = _t->soilHistory(); break;
        case 21: *reinterpret_cast<QVariantList*>(_v) = _t->co2History(); break;
        case 22: *reinterpret_cast<int*>(_v) = _t->historyCapacity(); break;
        case 23: *reinterpret_cast<bool*>(_v) = _t->autoMode(); break;
        case 24: *reinterpret_cast<QString*>(_v) = _t->modeLabel(); break;
        case 25: *reinterpret_cast<QStringList*>(_v) = _t->portNames(); break;
        case 26: *reinterpret_cast<QString*>(_v) = _t->selectedPortName(); break;
        case 27: *reinterpret_cast<int*>(_v) = _t->baudRate(); break;
        case 28: *reinterpret_cast<bool*>(_v) = _t->connected(); break;
        case 29: *reinterpret_cast<bool*>(_v) = _t->mockEnabled(); break;
        case 30: *reinterpret_cast<QString*>(_v) = _t->connectionStatus(); break;
        case 31: *reinterpret_cast<QString*>(_v) = _t->serialLog(); break;
        case 32: *reinterpret_cast<QString*>(_v) = _t->cameraIp(); break;
        case 33: *reinterpret_cast<QString*>(_v) = _t->rtspUrl(); break;
        case 34: *reinterpret_cast<bool*>(_v) = _t->udpOnline(); break;
        case 35: *reinterpret_cast<QString*>(_v) = _t->udpStatus(); break;
        case 36: *reinterpret_cast<QString*>(_v) = _t->k230Status(); break;
        case 37: *reinterpret_cast<QString*>(_v) = _t->pestStatus(); break;
        case 38: *reinterpret_cast<QString*>(_v) = _t->witherStatus(); break;
        case 39: *reinterpret_cast<QString*>(_v) = _t->videoAdvice(); break;
        case 40: *reinterpret_cast<ControlModel**>(_v) = _t->controlModel(); break;
        default: break;
        }
    }
    if (_c == QMetaObject::WriteProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 26: _t->setSelectedPortName(*reinterpret_cast<QString*>(_v)); break;
        case 27: _t->setBaudRate(*reinterpret_cast<int*>(_v)); break;
        case 29: _t->setMockEnabled(*reinterpret_cast<bool*>(_v)); break;
        case 32: _t->setCameraIp(*reinterpret_cast<QString*>(_v)); break;
        default: break;
        }
    }
}

const QMetaObject *AppController::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *AppController::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN13AppControllerE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int AppController::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 19)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 19;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 19)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 19;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 41;
    }
    return _id;
}

// SIGNAL 0
void AppController::currentTimeChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void AppController::telemetryChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void AppController::adviceChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void AppController::autoModeChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void AppController::portNamesChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void AppController::selectedPortNameChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void AppController::baudRateChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 6, nullptr);
}

// SIGNAL 7
void AppController::connectionStateChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 7, nullptr);
}

// SIGNAL 8
void AppController::mockEnabledChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 8, nullptr);
}

// SIGNAL 9
void AppController::serialLogChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 9, nullptr);
}

// SIGNAL 10
void AppController::historyChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 10, nullptr);
}

// SIGNAL 11
void AppController::videoStateChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 11, nullptr);
}
QT_WARNING_POP
