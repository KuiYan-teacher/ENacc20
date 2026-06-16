/****************************************************************************
** Meta object code from reading C++ file 'ecr_controller.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.13)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../src/core/ecr_controller.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ecr_controller.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.13. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_EcrController_t {
    QByteArrayData data[17];
    char stringdata0[191];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_EcrController_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_EcrController_t qt_meta_stringdata_EcrController = {
    {
QT_MOC_LITERAL(0, 0, 13), // "EcrController"
QT_MOC_LITERAL(1, 14, 11), // "initialized"
QT_MOC_LITERAL(2, 26, 0), // ""
QT_MOC_LITERAL(3, 27, 7), // "success"
QT_MOC_LITERAL(4, 35, 17), // "commStatusChanged"
QT_MOC_LITERAL(5, 53, 5), // "canOk"
QT_MOC_LITERAL(6, 59, 20), // "telegraphCommandSent"
QT_MOC_LITERAL(7, 80, 13), // "TelegraphGear"
QT_MOC_LITERAL(8, 94, 4), // "gear"
QT_MOC_LITERAL(9, 99, 24), // "controlTransferRequested"
QT_MOC_LITERAL(10, 124, 15), // "ControlPosition"
QT_MOC_LITERAL(11, 140, 4), // "from"
QT_MOC_LITERAL(12, 145, 2), // "to"
QT_MOC_LITERAL(13, 148, 12), // "sendCanFrame"
QT_MOC_LITERAL(14, 161, 8), // "CanFrame"
QT_MOC_LITERAL(15, 170, 5), // "frame"
QT_MOC_LITERAL(16, 176, 14) // "handleCanFrame"

    },
    "EcrController\0initialized\0\0success\0"
    "commStatusChanged\0canOk\0telegraphCommandSent\0"
    "TelegraphGear\0gear\0controlTransferRequested\0"
    "ControlPosition\0from\0to\0sendCanFrame\0"
    "CanFrame\0frame\0handleCanFrame"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_EcrController[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       6,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       5,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   44,    2, 0x06 /* Public */,
       4,    1,   47,    2, 0x06 /* Public */,
       6,    1,   50,    2, 0x06 /* Public */,
       9,    2,   53,    2, 0x06 /* Public */,
      13,    1,   58,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      16,    1,   61,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Bool,    3,
    QMetaType::Void, QMetaType::Bool,    5,
    QMetaType::Void, 0x80000000 | 7,    8,
    QMetaType::Void, 0x80000000 | 10, 0x80000000 | 10,   11,   12,
    QMetaType::Void, 0x80000000 | 14,   15,

 // slots: parameters
    QMetaType::Void, 0x80000000 | 14,   15,

       0        // eod
};

void EcrController::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<EcrController *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->initialized((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 1: _t->commStatusChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 2: _t->telegraphCommandSent((*reinterpret_cast< TelegraphGear(*)>(_a[1]))); break;
        case 3: _t->controlTransferRequested((*reinterpret_cast< ControlPosition(*)>(_a[1])),(*reinterpret_cast< ControlPosition(*)>(_a[2]))); break;
        case 4: _t->sendCanFrame((*reinterpret_cast< const CanFrame(*)>(_a[1]))); break;
        case 5: _t->handleCanFrame((*reinterpret_cast< const CanFrame(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (EcrController::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EcrController::initialized)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (EcrController::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EcrController::commStatusChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (EcrController::*)(TelegraphGear );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EcrController::telegraphCommandSent)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (EcrController::*)(ControlPosition , ControlPosition );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EcrController::controlTransferRequested)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (EcrController::*)(const CanFrame & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EcrController::sendCanFrame)) {
                *result = 4;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject EcrController::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_EcrController.data,
    qt_meta_data_EcrController,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *EcrController::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *EcrController::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_EcrController.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int EcrController::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 6)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 6;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 6)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 6;
    }
    return _id;
}

// SIGNAL 0
void EcrController::initialized(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void EcrController::commStatusChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void EcrController::telegraphCommandSent(TelegraphGear _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void EcrController::controlTransferRequested(ControlPosition _t1, ControlPosition _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void EcrController::sendCanFrame(const CanFrame & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
