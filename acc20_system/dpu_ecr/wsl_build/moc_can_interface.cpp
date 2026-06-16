/****************************************************************************
** Meta object code from reading C++ file 'can_interface.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.13)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../common/can_interface.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'can_interface.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.13. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_CanInterface_t {
    QByteArrayData data[19];
    char stringdata0[236];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_CanInterface_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_CanInterface_t qt_meta_stringdata_CanInterface = {
    {
QT_MOC_LITERAL(0, 0, 12), // "CanInterface"
QT_MOC_LITERAL(1, 13, 13), // "frameReceived"
QT_MOC_LITERAL(2, 27, 0), // ""
QT_MOC_LITERAL(3, 28, 8), // "CanFrame"
QT_MOC_LITERAL(4, 37, 5), // "frame"
QT_MOC_LITERAL(5, 43, 16), // "canStatusChanged"
QT_MOC_LITERAL(6, 60, 7), // "channel"
QT_MOC_LITERAL(7, 68, 7), // "healthy"
QT_MOC_LITERAL(8, 76, 15), // "channelSwitched"
QT_MOC_LITERAL(9, 92, 10), // "newChannel"
QT_MOC_LITERAL(10, 103, 8), // "canError"
QT_MOC_LITERAL(11, 112, 8), // "errorMsg"
QT_MOC_LITERAL(12, 121, 15), // "onHeartbeatTick"
QT_MOC_LITERAL(13, 137, 20), // "onCan0FramesReceived"
QT_MOC_LITERAL(14, 158, 20), // "onCan1FramesReceived"
QT_MOC_LITERAL(15, 179, 11), // "onCan0Error"
QT_MOC_LITERAL(16, 191, 26), // "QCanBusDevice::CanBusError"
QT_MOC_LITERAL(17, 218, 5), // "error"
QT_MOC_LITERAL(18, 224, 11) // "onCan1Error"

    },
    "CanInterface\0frameReceived\0\0CanFrame\0"
    "frame\0canStatusChanged\0channel\0healthy\0"
    "channelSwitched\0newChannel\0canError\0"
    "errorMsg\0onHeartbeatTick\0onCan0FramesReceived\0"
    "onCan1FramesReceived\0onCan0Error\0"
    "QCanBusDevice::CanBusError\0error\0"
    "onCan1Error"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_CanInterface[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       9,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       4,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   59,    2, 0x06 /* Public */,
       5,    2,   62,    2, 0x06 /* Public */,
       8,    1,   67,    2, 0x06 /* Public */,
      10,    1,   70,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      12,    0,   73,    2, 0x08 /* Private */,
      13,    0,   74,    2, 0x08 /* Private */,
      14,    0,   75,    2, 0x08 /* Private */,
      15,    1,   76,    2, 0x08 /* Private */,
      18,    1,   79,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void, QMetaType::Int, QMetaType::Int,    6,    7,
    QMetaType::Void, QMetaType::Int,    9,
    QMetaType::Void, QMetaType::QString,   11,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 16,   17,
    QMetaType::Void, 0x80000000 | 16,   17,

       0        // eod
};

void CanInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<CanInterface *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->frameReceived((*reinterpret_cast< const CanFrame(*)>(_a[1]))); break;
        case 1: _t->canStatusChanged((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 2: _t->channelSwitched((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 3: _t->canError((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 4: _t->onHeartbeatTick(); break;
        case 5: _t->onCan0FramesReceived(); break;
        case 6: _t->onCan1FramesReceived(); break;
        case 7: _t->onCan0Error((*reinterpret_cast< QCanBusDevice::CanBusError(*)>(_a[1]))); break;
        case 8: _t->onCan1Error((*reinterpret_cast< QCanBusDevice::CanBusError(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (CanInterface::*)(const CanFrame & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CanInterface::frameReceived)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (CanInterface::*)(int , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CanInterface::canStatusChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (CanInterface::*)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CanInterface::channelSwitched)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (CanInterface::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CanInterface::canError)) {
                *result = 3;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject CanInterface::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_CanInterface.data,
    qt_meta_data_CanInterface,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *CanInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *CanInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_CanInterface.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int CanInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 9)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 9;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 9)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 9;
    }
    return _id;
}

// SIGNAL 0
void CanInterface::frameReceived(const CanFrame & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void CanInterface::canStatusChanged(int _t1, int _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void CanInterface::channelSwitched(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void CanInterface::canError(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
