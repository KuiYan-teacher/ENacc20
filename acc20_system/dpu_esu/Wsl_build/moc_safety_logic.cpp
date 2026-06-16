/****************************************************************************
** Meta object code from reading C++ file 'safety_logic.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../src/core/safety_logic.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'safety_logic.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_SafetyLogic_t {
    QByteArrayData data[15];
    char stringdata0[170];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_SafetyLogic_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_SafetyLogic_t qt_meta_stringdata_SafetyLogic = {
    {
QT_MOC_LITERAL(0, 0, 11), // "SafetyLogic"
QT_MOC_LITERAL(1, 12, 14), // "alarmTriggered"
QT_MOC_LITERAL(2, 27, 0), // ""
QT_MOC_LITERAL(3, 28, 13), // "SafetyParamId"
QT_MOC_LITERAL(4, 42, 7), // "paramId"
QT_MOC_LITERAL(5, 50, 9), // "AlarmType"
QT_MOC_LITERAL(6, 60, 9), // "alarmType"
QT_MOC_LITERAL(7, 70, 7), // "message"
QT_MOC_LITERAL(8, 78, 14), // "alarmCancelled"
QT_MOC_LITERAL(9, 93, 17), // "alarmStateChanged"
QT_MOC_LITERAL(10, 111, 10), // "AlarmState"
QT_MOC_LITERAL(11, 122, 8), // "newState"
QT_MOC_LITERAL(12, 131, 15), // "slowDownCommand"
QT_MOC_LITERAL(13, 147, 6), // "active"
QT_MOC_LITERAL(14, 154, 15) // "shutDownCommand"

    },
    "SafetyLogic\0alarmTriggered\0\0SafetyParamId\0"
    "paramId\0AlarmType\0alarmType\0message\0"
    "alarmCancelled\0alarmStateChanged\0"
    "AlarmState\0newState\0slowDownCommand\0"
    "active\0shutDownCommand"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_SafetyLogic[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       5,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       5,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    3,   39,    2, 0x06 /* Public */,
       8,    1,   46,    2, 0x06 /* Public */,
       9,    2,   49,    2, 0x06 /* Public */,
      12,    1,   54,    2, 0x06 /* Public */,
      14,    1,   57,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3, 0x80000000 | 5, QMetaType::QString,    4,    6,    7,
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void, 0x80000000 | 3, 0x80000000 | 10,    4,   11,
    QMetaType::Void, QMetaType::Bool,   13,
    QMetaType::Void, QMetaType::Bool,   13,

       0        // eod
};

void SafetyLogic::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<SafetyLogic *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->alarmTriggered((*reinterpret_cast< SafetyParamId(*)>(_a[1])),(*reinterpret_cast< AlarmType(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        case 1: _t->alarmCancelled((*reinterpret_cast< SafetyParamId(*)>(_a[1]))); break;
        case 2: _t->alarmStateChanged((*reinterpret_cast< SafetyParamId(*)>(_a[1])),(*reinterpret_cast< AlarmState(*)>(_a[2]))); break;
        case 3: _t->slowDownCommand((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 4: _t->shutDownCommand((*reinterpret_cast< bool(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (SafetyLogic::*)(SafetyParamId , AlarmType , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SafetyLogic::alarmTriggered)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (SafetyLogic::*)(SafetyParamId );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SafetyLogic::alarmCancelled)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (SafetyLogic::*)(SafetyParamId , AlarmState );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SafetyLogic::alarmStateChanged)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (SafetyLogic::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SafetyLogic::slowDownCommand)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (SafetyLogic::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SafetyLogic::shutDownCommand)) {
                *result = 4;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject SafetyLogic::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_SafetyLogic.data,
    qt_meta_data_SafetyLogic,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *SafetyLogic::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *SafetyLogic::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_SafetyLogic.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int SafetyLogic::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 5)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 5;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 5)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 5;
    }
    return _id;
}

// SIGNAL 0
void SafetyLogic::alarmTriggered(SafetyParamId _t1, AlarmType _t2, const QString & _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void SafetyLogic::alarmCancelled(SafetyParamId _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void SafetyLogic::alarmStateChanged(SafetyParamId _t1, AlarmState _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void SafetyLogic::slowDownCommand(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void SafetyLogic::shutDownCommand(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
