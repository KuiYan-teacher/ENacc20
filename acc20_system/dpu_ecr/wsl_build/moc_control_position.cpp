/****************************************************************************
** Meta object code from reading C++ file 'control_position.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.13)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../src/core/control_position.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'control_position.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.13. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_ControlPositionManager_t {
    QByteArrayData data[18];
    char stringdata0[234];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_ControlPositionManager_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_ControlPositionManager_t qt_meta_stringdata_ControlPositionManager = {
    {
QT_MOC_LITERAL(0, 0, 22), // "ControlPositionManager"
QT_MOC_LITERAL(1, 23, 14), // "controlChanged"
QT_MOC_LITERAL(2, 38, 0), // ""
QT_MOC_LITERAL(3, 39, 15), // "ControlPosition"
QT_MOC_LITERAL(4, 55, 8), // "previous"
QT_MOC_LITERAL(5, 64, 7), // "current"
QT_MOC_LITERAL(6, 72, 17), // "transferRequested"
QT_MOC_LITERAL(7, 90, 4), // "from"
QT_MOC_LITERAL(8, 95, 2), // "to"
QT_MOC_LITERAL(9, 98, 15), // "transferTimeout"
QT_MOC_LITERAL(10, 114, 6), // "target"
QT_MOC_LITERAL(11, 121, 16), // "transferRejected"
QT_MOC_LITERAL(12, 138, 18), // "localSwitchChanged"
QT_MOC_LITERAL(13, 157, 19), // "LocalSwitchPosition"
QT_MOC_LITERAL(14, 177, 3), // "pos"
QT_MOC_LITERAL(15, 181, 16), // "ecrSwitchChanged"
QT_MOC_LITERAL(16, 198, 17), // "EcrSwitchPosition"
QT_MOC_LITERAL(17, 216, 17) // "onTransferTimeout"

    },
    "ControlPositionManager\0controlChanged\0"
    "\0ControlPosition\0previous\0current\0"
    "transferRequested\0from\0to\0transferTimeout\0"
    "target\0transferRejected\0localSwitchChanged\0"
    "LocalSwitchPosition\0pos\0ecrSwitchChanged\0"
    "EcrSwitchPosition\0onTransferTimeout"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_ControlPositionManager[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       7,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       6,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   49,    2, 0x06 /* Public */,
       6,    2,   54,    2, 0x06 /* Public */,
       9,    1,   59,    2, 0x06 /* Public */,
      11,    2,   62,    2, 0x06 /* Public */,
      12,    1,   67,    2, 0x06 /* Public */,
      15,    1,   70,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      17,    0,   73,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3, 0x80000000 | 3,    4,    5,
    QMetaType::Void, 0x80000000 | 3, 0x80000000 | 3,    7,    8,
    QMetaType::Void, 0x80000000 | 3,   10,
    QMetaType::Void, 0x80000000 | 3, 0x80000000 | 3,    7,    8,
    QMetaType::Void, 0x80000000 | 13,   14,
    QMetaType::Void, 0x80000000 | 16,   14,

 // slots: parameters
    QMetaType::Void,

       0        // eod
};

void ControlPositionManager::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<ControlPositionManager *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->controlChanged((*reinterpret_cast< ControlPosition(*)>(_a[1])),(*reinterpret_cast< ControlPosition(*)>(_a[2]))); break;
        case 1: _t->transferRequested((*reinterpret_cast< ControlPosition(*)>(_a[1])),(*reinterpret_cast< ControlPosition(*)>(_a[2]))); break;
        case 2: _t->transferTimeout((*reinterpret_cast< ControlPosition(*)>(_a[1]))); break;
        case 3: _t->transferRejected((*reinterpret_cast< ControlPosition(*)>(_a[1])),(*reinterpret_cast< ControlPosition(*)>(_a[2]))); break;
        case 4: _t->localSwitchChanged((*reinterpret_cast< LocalSwitchPosition(*)>(_a[1]))); break;
        case 5: _t->ecrSwitchChanged((*reinterpret_cast< EcrSwitchPosition(*)>(_a[1]))); break;
        case 6: _t->onTransferTimeout(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (ControlPositionManager::*)(ControlPosition , ControlPosition );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ControlPositionManager::controlChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (ControlPositionManager::*)(ControlPosition , ControlPosition );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ControlPositionManager::transferRequested)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (ControlPositionManager::*)(ControlPosition );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ControlPositionManager::transferTimeout)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (ControlPositionManager::*)(ControlPosition , ControlPosition );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ControlPositionManager::transferRejected)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (ControlPositionManager::*)(LocalSwitchPosition );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ControlPositionManager::localSwitchChanged)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (ControlPositionManager::*)(EcrSwitchPosition );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ControlPositionManager::ecrSwitchChanged)) {
                *result = 5;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject ControlPositionManager::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_ControlPositionManager.data,
    qt_meta_data_ControlPositionManager,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *ControlPositionManager::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *ControlPositionManager::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_ControlPositionManager.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int ControlPositionManager::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 7)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 7;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 7)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 7;
    }
    return _id;
}

// SIGNAL 0
void ControlPositionManager::controlChanged(ControlPosition _t1, ControlPosition _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void ControlPositionManager::transferRequested(ControlPosition _t1, ControlPosition _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void ControlPositionManager::transferTimeout(ControlPosition _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void ControlPositionManager::transferRejected(ControlPosition _t1, ControlPosition _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void ControlPositionManager::localSwitchChanged(LocalSwitchPosition _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void ControlPositionManager::ecrSwitchChanged(EcrSwitchPosition _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
