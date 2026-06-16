/****************************************************************************
** Meta object code from reading C++ file 'ltulever.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.12.12)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../src/ui/widgets/ltulever.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ltulever.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.12.12. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_LTULever_t {
    QByteArrayData data[23];
    char stringdata0[199];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_LTULever_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_LTULever_t qt_meta_stringdata_LTULever = {
    {
QT_MOC_LITERAL(0, 0, 8), // "LTULever"
QT_MOC_LITERAL(1, 9, 12), // "valueChanged"
QT_MOC_LITERAL(2, 22, 0), // ""
QT_MOC_LITERAL(3, 23, 5), // "value"
QT_MOC_LITERAL(4, 29, 18), // "valueChangeStarted"
QT_MOC_LITERAL(5, 48, 19), // "valueChangeFinished"
QT_MOC_LITERAL(6, 68, 11), // "gearChanged"
QT_MOC_LITERAL(7, 80, 13), // "TelegraphGear"
QT_MOC_LITERAL(8, 94, 4), // "gear"
QT_MOC_LITERAL(9, 99, 8), // "setValue"
QT_MOC_LITERAL(10, 108, 1), // "v"
QT_MOC_LITERAL(11, 110, 10), // "setMinimum"
QT_MOC_LITERAL(12, 121, 3), // "min"
QT_MOC_LITERAL(13, 125, 10), // "setMaximum"
QT_MOC_LITERAL(14, 136, 3), // "max"
QT_MOC_LITERAL(15, 140, 8), // "setRange"
QT_MOC_LITERAL(16, 149, 12), // "setEnabledEx"
QT_MOC_LITERAL(17, 162, 2), // "en"
QT_MOC_LITERAL(18, 165, 7), // "setGear"
QT_MOC_LITERAL(19, 173, 1), // "g"
QT_MOC_LITERAL(20, 175, 7), // "minimum"
QT_MOC_LITERAL(21, 183, 7), // "maximum"
QT_MOC_LITERAL(22, 191, 7) // "enabled"

    },
    "LTULever\0valueChanged\0\0value\0"
    "valueChangeStarted\0valueChangeFinished\0"
    "gearChanged\0TelegraphGear\0gear\0setValue\0"
    "v\0setMinimum\0min\0setMaximum\0max\0"
    "setRange\0setEnabledEx\0en\0setGear\0g\0"
    "minimum\0maximum\0enabled"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_LTULever[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      10,   14, // methods
       4,   94, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       4,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   64,    2, 0x06 /* Public */,
       4,    0,   67,    2, 0x06 /* Public */,
       5,    1,   68,    2, 0x06 /* Public */,
       6,    1,   71,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       9,    1,   74,    2, 0x0a /* Public */,
      11,    1,   77,    2, 0x0a /* Public */,
      13,    1,   80,    2, 0x0a /* Public */,
      15,    2,   83,    2, 0x0a /* Public */,
      16,    1,   88,    2, 0x0a /* Public */,
      18,    1,   91,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int,    3,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,    3,
    QMetaType::Void, 0x80000000 | 7,    8,

 // slots: parameters
    QMetaType::Void, QMetaType::Int,   10,
    QMetaType::Void, QMetaType::Int,   12,
    QMetaType::Void, QMetaType::Int,   14,
    QMetaType::Void, QMetaType::Int, QMetaType::Int,   12,   14,
    QMetaType::Void, QMetaType::Bool,   17,
    QMetaType::Void, 0x80000000 | 7,   19,

 // properties: name, type, flags
       3, QMetaType::Int, 0x00495103,
      20, QMetaType::Int, 0x00095103,
      21, QMetaType::Int, 0x00095103,
      22, QMetaType::Bool, 0x00095003,

 // properties: notify_signal_id
       0,
       0,
       0,
       0,

       0        // eod
};

void LTULever::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<LTULever *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->valueChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 1: _t->valueChangeStarted(); break;
        case 2: _t->valueChangeFinished((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 3: _t->gearChanged((*reinterpret_cast< TelegraphGear(*)>(_a[1]))); break;
        case 4: _t->setValue((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 5: _t->setMinimum((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 6: _t->setMaximum((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 7: _t->setRange((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 8: _t->setEnabledEx((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 9: _t->setGear((*reinterpret_cast< TelegraphGear(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (LTULever::*)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&LTULever::valueChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (LTULever::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&LTULever::valueChangeStarted)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (LTULever::*)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&LTULever::valueChangeFinished)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (LTULever::*)(TelegraphGear );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&LTULever::gearChanged)) {
                *result = 3;
                return;
            }
        }
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty) {
        auto *_t = static_cast<LTULever *>(_o);
        Q_UNUSED(_t)
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< int*>(_v) = _t->value(); break;
        case 1: *reinterpret_cast< int*>(_v) = _t->minimum(); break;
        case 2: *reinterpret_cast< int*>(_v) = _t->maximum(); break;
        case 3: *reinterpret_cast< bool*>(_v) = _t->isEnabledEx(); break;
        default: break;
        }
    } else if (_c == QMetaObject::WriteProperty) {
        auto *_t = static_cast<LTULever *>(_o);
        Q_UNUSED(_t)
        void *_v = _a[0];
        switch (_id) {
        case 0: _t->setValue(*reinterpret_cast< int*>(_v)); break;
        case 1: _t->setMinimum(*reinterpret_cast< int*>(_v)); break;
        case 2: _t->setMaximum(*reinterpret_cast< int*>(_v)); break;
        case 3: _t->setEnabledEx(*reinterpret_cast< bool*>(_v)); break;
        default: break;
        }
    } else if (_c == QMetaObject::ResetProperty) {
    }
#endif // QT_NO_PROPERTIES
}

QT_INIT_METAOBJECT const QMetaObject LTULever::staticMetaObject = { {
    &QWidget::staticMetaObject,
    qt_meta_stringdata_LTULever.data,
    qt_meta_data_LTULever,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *LTULever::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *LTULever::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_LTULever.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int LTULever::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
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
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 4;
    } else if (_c == QMetaObject::QueryPropertyDesignable) {
        _id -= 4;
    } else if (_c == QMetaObject::QueryPropertyScriptable) {
        _id -= 4;
    } else if (_c == QMetaObject::QueryPropertyStored) {
        _id -= 4;
    } else if (_c == QMetaObject::QueryPropertyEditable) {
        _id -= 4;
    } else if (_c == QMetaObject::QueryPropertyUser) {
        _id -= 4;
    }
#endif // QT_NO_PROPERTIES
    return _id;
}

// SIGNAL 0
void LTULever::valueChanged(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void LTULever::valueChangeStarted()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void LTULever::valueChangeFinished(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void LTULever::gearChanged(TelegraphGear _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
