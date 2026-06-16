/****************************************************************************
** Meta object code from reading C++ file 'ltu_controller.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../src/core/ltu_controller.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ltu_controller.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_LtuController_t {
    QByteArrayData data[15];
    char stringdata0[199];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_LtuController_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_LtuController_t qt_meta_stringdata_LtuController = {
    {
QT_MOC_LITERAL(0, 0, 13), // "LtuController"
QT_MOC_LITERAL(1, 14, 20), // "leverPositionChanged"
QT_MOC_LITERAL(2, 35, 0), // ""
QT_MOC_LITERAL(3, 36, 8), // "position"
QT_MOC_LITERAL(4, 45, 13), // "TelegraphGear"
QT_MOC_LITERAL(5, 59, 4), // "gear"
QT_MOC_LITERAL(6, 64, 22), // "emergencyStopTriggered"
QT_MOC_LITERAL(7, 87, 15), // "auxStateChanged"
QT_MOC_LITERAL(8, 103, 17), // "AuxTelegraphState"
QT_MOC_LITERAL(9, 121, 5), // "state"
QT_MOC_LITERAL(10, 127, 24), // "wrongWayIndicatorChanged"
QT_MOC_LITERAL(11, 152, 2), // "on"
QT_MOC_LITERAL(12, 155, 19), // "commandStateChanged"
QT_MOC_LITERAL(13, 175, 9), // "inCommand"
QT_MOC_LITERAL(14, 185, 13) // "onDataRefresh"

    },
    "LtuController\0leverPositionChanged\0\0"
    "position\0TelegraphGear\0gear\0"
    "emergencyStopTriggered\0auxStateChanged\0"
    "AuxTelegraphState\0state\0"
    "wrongWayIndicatorChanged\0on\0"
    "commandStateChanged\0inCommand\0"
    "onDataRefresh"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_LtuController[] = {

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
       1,    2,   44,    2, 0x06 /* Public */,
       6,    0,   49,    2, 0x06 /* Public */,
       7,    1,   50,    2, 0x06 /* Public */,
      10,    1,   53,    2, 0x06 /* Public */,
      12,    1,   56,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      14,    0,   59,    2, 0x09 /* Protected */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int, 0x80000000 | 4,    3,    5,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 8,    9,
    QMetaType::Void, QMetaType::Bool,   11,
    QMetaType::Void, QMetaType::Bool,   13,

 // slots: parameters
    QMetaType::Void,

       0        // eod
};

void LtuController::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<LtuController *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->leverPositionChanged((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< TelegraphGear(*)>(_a[2]))); break;
        case 1: _t->emergencyStopTriggered(); break;
        case 2: _t->auxStateChanged((*reinterpret_cast< AuxTelegraphState(*)>(_a[1]))); break;
        case 3: _t->wrongWayIndicatorChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 4: _t->commandStateChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 5: _t->onDataRefresh(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (LtuController::*)(int , TelegraphGear );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&LtuController::leverPositionChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (LtuController::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&LtuController::emergencyStopTriggered)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (LtuController::*)(AuxTelegraphState );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&LtuController::auxStateChanged)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (LtuController::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&LtuController::wrongWayIndicatorChanged)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (LtuController::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&LtuController::commandStateChanged)) {
                *result = 4;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject LtuController::staticMetaObject = { {
    QMetaObject::SuperData::link<DpuBase::staticMetaObject>(),
    qt_meta_stringdata_LtuController.data,
    qt_meta_data_LtuController,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *LtuController::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *LtuController::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_LtuController.stringdata0))
        return static_cast<void*>(this);
    return DpuBase::qt_metacast(_clname);
}

int LtuController::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = DpuBase::qt_metacall(_c, _id, _a);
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
void LtuController::leverPositionChanged(int _t1, TelegraphGear _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void LtuController::emergencyStopTriggered()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void LtuController::auxStateChanged(AuxTelegraphState _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void LtuController::wrongWayIndicatorChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void LtuController::commandStateChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
