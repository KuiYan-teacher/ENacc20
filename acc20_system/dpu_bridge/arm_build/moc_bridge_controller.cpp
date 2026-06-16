/****************************************************************************
** Meta object code from reading C++ file 'bridge_controller.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.12.12)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../src/core/bridge_controller.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'bridge_controller.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.12.12. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_BridgeController_t {
    QByteArrayData data[21];
    char stringdata0[263];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_BridgeController_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_BridgeController_t qt_meta_stringdata_BridgeController = {
    {
QT_MOC_LITERAL(0, 0, 16), // "BridgeController"
QT_MOC_LITERAL(1, 17, 11), // "initialized"
QT_MOC_LITERAL(2, 29, 0), // ""
QT_MOC_LITERAL(3, 30, 7), // "success"
QT_MOC_LITERAL(4, 38, 17), // "commStatusChanged"
QT_MOC_LITERAL(5, 56, 5), // "canOk"
QT_MOC_LITERAL(6, 62, 8), // "modbusOk"
QT_MOC_LITERAL(7, 71, 12), // "sendCanFrame"
QT_MOC_LITERAL(8, 84, 8), // "CanFrame"
QT_MOC_LITERAL(9, 93, 5), // "frame"
QT_MOC_LITERAL(10, 99, 14), // "handleCanFrame"
QT_MOC_LITERAL(11, 114, 19), // "updateLeverPosition"
QT_MOC_LITERAL(12, 134, 3), // "pos"
QT_MOC_LITERAL(13, 138, 20), // "requestControlChange"
QT_MOC_LITERAL(14, 159, 6), // "target"
QT_MOC_LITERAL(15, 166, 13), // "emergencyStop"
QT_MOC_LITERAL(16, 180, 18), // "resetEmergencyStop"
QT_MOC_LITERAL(17, 199, 17), // "acknowledgeAlarms"
QT_MOC_LITERAL(18, 217, 14), // "cancelSlowdown"
QT_MOC_LITERAL(19, 232, 14), // "cancelShutdown"
QT_MOC_LITERAL(20, 247, 15) // "processCanFrame"

    },
    "BridgeController\0initialized\0\0success\0"
    "commStatusChanged\0canOk\0modbusOk\0"
    "sendCanFrame\0CanFrame\0frame\0handleCanFrame\0"
    "updateLeverPosition\0pos\0requestControlChange\0"
    "target\0emergencyStop\0resetEmergencyStop\0"
    "acknowledgeAlarms\0cancelSlowdown\0"
    "cancelShutdown\0processCanFrame"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_BridgeController[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      12,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   74,    2, 0x06 /* Public */,
       4,    2,   77,    2, 0x06 /* Public */,
       7,    1,   82,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      10,    1,   85,    2, 0x0a /* Public */,
      11,    1,   88,    2, 0x0a /* Public */,
      13,    1,   91,    2, 0x0a /* Public */,
      15,    0,   94,    2, 0x0a /* Public */,
      16,    0,   95,    2, 0x0a /* Public */,
      17,    0,   96,    2, 0x0a /* Public */,
      18,    0,   97,    2, 0x0a /* Public */,
      19,    0,   98,    2, 0x0a /* Public */,
      20,    1,   99,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Bool,    3,
    QMetaType::Void, QMetaType::Bool, QMetaType::Bool,    5,    6,
    QMetaType::Void, 0x80000000 | 8,    9,

 // slots: parameters
    QMetaType::Void, 0x80000000 | 8,    9,
    QMetaType::Void, QMetaType::Int,   12,
    QMetaType::Void, QMetaType::Int,   14,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 8,    9,

       0        // eod
};

void BridgeController::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<BridgeController *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->initialized((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 1: _t->commStatusChanged((*reinterpret_cast< bool(*)>(_a[1])),(*reinterpret_cast< bool(*)>(_a[2]))); break;
        case 2: _t->sendCanFrame((*reinterpret_cast< const CanFrame(*)>(_a[1]))); break;
        case 3: _t->handleCanFrame((*reinterpret_cast< const CanFrame(*)>(_a[1]))); break;
        case 4: _t->updateLeverPosition((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 5: _t->requestControlChange((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 6: _t->emergencyStop(); break;
        case 7: _t->resetEmergencyStop(); break;
        case 8: _t->acknowledgeAlarms(); break;
        case 9: _t->cancelSlowdown(); break;
        case 10: _t->cancelShutdown(); break;
        case 11: _t->processCanFrame((*reinterpret_cast< const CanFrame(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (BridgeController::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&BridgeController::initialized)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (BridgeController::*)(bool , bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&BridgeController::commStatusChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (BridgeController::*)(const CanFrame & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&BridgeController::sendCanFrame)) {
                *result = 2;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject BridgeController::staticMetaObject = { {
    &DpuBase::staticMetaObject,
    qt_meta_stringdata_BridgeController.data,
    qt_meta_data_BridgeController,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *BridgeController::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *BridgeController::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_BridgeController.stringdata0))
        return static_cast<void*>(this);
    return DpuBase::qt_metacast(_clname);
}

int BridgeController::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = DpuBase::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 12)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 12;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 12)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 12;
    }
    return _id;
}

// SIGNAL 0
void BridgeController::initialized(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void BridgeController::commStatusChanged(bool _t1, bool _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void BridgeController::sendCanFrame(const CanFrame & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
