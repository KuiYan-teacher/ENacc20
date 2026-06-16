/****************************************************************************
** Meta object code from reading C++ file 'engine_data.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.13)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../src/core/engine_data.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'engine_data.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.13. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_EngineDataModel_t {
    QByteArrayData data[22];
    char stringdata0[277];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_EngineDataModel_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_EngineDataModel_t qt_meta_stringdata_EngineDataModel = {
    {
QT_MOC_LITERAL(0, 0, 15), // "EngineDataModel"
QT_MOC_LITERAL(1, 16, 10), // "rpmChanged"
QT_MOC_LITERAL(2, 27, 0), // ""
QT_MOC_LITERAL(3, 28, 7), // "current"
QT_MOC_LITERAL(4, 36, 8), // "setpoint"
QT_MOC_LITERAL(5, 45, 20), // "leverPositionChanged"
QT_MOC_LITERAL(6, 66, 3), // "pos"
QT_MOC_LITERAL(7, 70, 16), // "fuelIndexChanged"
QT_MOC_LITERAL(8, 87, 3), // "idx"
QT_MOC_LITERAL(9, 91, 18), // "airPressureChanged"
QT_MOC_LITERAL(10, 110, 3), // "bar"
QT_MOC_LITERAL(11, 114, 22), // "controlPositionChanged"
QT_MOC_LITERAL(12, 137, 15), // "ControlPosition"
QT_MOC_LITERAL(13, 153, 15), // "auxStateChanged"
QT_MOC_LITERAL(14, 169, 17), // "AuxTelegraphState"
QT_MOC_LITERAL(15, 187, 5), // "state"
QT_MOC_LITERAL(16, 193, 11), // "gearChanged"
QT_MOC_LITERAL(17, 205, 13), // "TelegraphGear"
QT_MOC_LITERAL(18, 219, 4), // "gear"
QT_MOC_LITERAL(19, 224, 16), // "alarmListChanged"
QT_MOC_LITERAL(20, 241, 18), // "systemFlagsChanged"
QT_MOC_LITERAL(21, 260, 16) // "rpmLimitsChanged"

    },
    "EngineDataModel\0rpmChanged\0\0current\0"
    "setpoint\0leverPositionChanged\0pos\0"
    "fuelIndexChanged\0idx\0airPressureChanged\0"
    "bar\0controlPositionChanged\0ControlPosition\0"
    "auxStateChanged\0AuxTelegraphState\0"
    "state\0gearChanged\0TelegraphGear\0gear\0"
    "alarmListChanged\0systemFlagsChanged\0"
    "rpmLimitsChanged"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_EngineDataModel[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      10,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
      10,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   64,    2, 0x06 /* Public */,
       5,    1,   69,    2, 0x06 /* Public */,
       7,    1,   72,    2, 0x06 /* Public */,
       9,    1,   75,    2, 0x06 /* Public */,
      11,    1,   78,    2, 0x06 /* Public */,
      13,    1,   81,    2, 0x06 /* Public */,
      16,    1,   84,    2, 0x06 /* Public */,
      19,    0,   87,    2, 0x06 /* Public */,
      20,    0,   88,    2, 0x06 /* Public */,
      21,    0,   89,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int, QMetaType::Int,    3,    4,
    QMetaType::Void, QMetaType::Int,    6,
    QMetaType::Void, QMetaType::Int,    8,
    QMetaType::Void, QMetaType::Int,   10,
    QMetaType::Void, 0x80000000 | 12,    6,
    QMetaType::Void, 0x80000000 | 14,   15,
    QMetaType::Void, 0x80000000 | 17,   18,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void EngineDataModel::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<EngineDataModel *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->rpmChanged((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 1: _t->leverPositionChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 2: _t->fuelIndexChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 3: _t->airPressureChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 4: _t->controlPositionChanged((*reinterpret_cast< ControlPosition(*)>(_a[1]))); break;
        case 5: _t->auxStateChanged((*reinterpret_cast< AuxTelegraphState(*)>(_a[1]))); break;
        case 6: _t->gearChanged((*reinterpret_cast< TelegraphGear(*)>(_a[1]))); break;
        case 7: _t->alarmListChanged(); break;
        case 8: _t->systemFlagsChanged(); break;
        case 9: _t->rpmLimitsChanged(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (EngineDataModel::*)(int , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EngineDataModel::rpmChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (EngineDataModel::*)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EngineDataModel::leverPositionChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (EngineDataModel::*)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EngineDataModel::fuelIndexChanged)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (EngineDataModel::*)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EngineDataModel::airPressureChanged)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (EngineDataModel::*)(ControlPosition );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EngineDataModel::controlPositionChanged)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (EngineDataModel::*)(AuxTelegraphState );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EngineDataModel::auxStateChanged)) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (EngineDataModel::*)(TelegraphGear );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EngineDataModel::gearChanged)) {
                *result = 6;
                return;
            }
        }
        {
            using _t = void (EngineDataModel::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EngineDataModel::alarmListChanged)) {
                *result = 7;
                return;
            }
        }
        {
            using _t = void (EngineDataModel::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EngineDataModel::systemFlagsChanged)) {
                *result = 8;
                return;
            }
        }
        {
            using _t = void (EngineDataModel::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EngineDataModel::rpmLimitsChanged)) {
                *result = 9;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject EngineDataModel::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_EngineDataModel.data,
    qt_meta_data_EngineDataModel,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *EngineDataModel::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *EngineDataModel::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_EngineDataModel.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int EngineDataModel::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 10)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 10;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 10)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 10;
    }
    return _id;
}

// SIGNAL 0
void EngineDataModel::rpmChanged(int _t1, int _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void EngineDataModel::leverPositionChanged(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void EngineDataModel::fuelIndexChanged(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void EngineDataModel::airPressureChanged(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void EngineDataModel::controlPositionChanged(ControlPosition _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void EngineDataModel::auxStateChanged(AuxTelegraphState _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}

// SIGNAL 6
void EngineDataModel::gearChanged(TelegraphGear _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 6, _a);
}

// SIGNAL 7
void EngineDataModel::alarmListChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 7, nullptr);
}

// SIGNAL 8
void EngineDataModel::systemFlagsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 8, nullptr);
}

// SIGNAL 9
void EngineDataModel::rpmLimitsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 9, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
