/****************************************************************************
** Meta object code from reading C++ file 'acp_misc_page.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.12.12)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../src/ui/acp_misc_page.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'acp_misc_page.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.12.12. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_AcpMiscPage_t {
    QByteArrayData data[8];
    char stringdata0[107];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_AcpMiscPage_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_AcpMiscPage_t qt_meta_stringdata_AcpMiscPage = {
    {
QT_MOC_LITERAL(0, 0, 11), // "AcpMiscPage"
QT_MOC_LITERAL(1, 12, 14), // "dimmingChanged"
QT_MOC_LITERAL(2, 27, 0), // ""
QT_MOC_LITERAL(3, 28, 7), // "percent"
QT_MOC_LITERAL(4, 36, 17), // "lampTestRequested"
QT_MOC_LITERAL(5, 54, 18), // "alarmTestRequested"
QT_MOC_LITERAL(6, 73, 19), // "returnHomeRequested"
QT_MOC_LITERAL(7, 93, 13) // "retranslateUi"

    },
    "AcpMiscPage\0dimmingChanged\0\0percent\0"
    "lampTestRequested\0alarmTestRequested\0"
    "returnHomeRequested\0retranslateUi"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_AcpMiscPage[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       5,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       4,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   39,    2, 0x06 /* Public */,
       4,    0,   42,    2, 0x06 /* Public */,
       5,    0,   43,    2, 0x06 /* Public */,
       6,    0,   44,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       7,    0,   45,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int,    3,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void,

       0        // eod
};

void AcpMiscPage::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<AcpMiscPage *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->dimmingChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 1: _t->lampTestRequested(); break;
        case 2: _t->alarmTestRequested(); break;
        case 3: _t->returnHomeRequested(); break;
        case 4: _t->retranslateUi(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (AcpMiscPage::*)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&AcpMiscPage::dimmingChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (AcpMiscPage::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&AcpMiscPage::lampTestRequested)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (AcpMiscPage::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&AcpMiscPage::alarmTestRequested)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (AcpMiscPage::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&AcpMiscPage::returnHomeRequested)) {
                *result = 3;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject AcpMiscPage::staticMetaObject = { {
    &QWidget::staticMetaObject,
    qt_meta_stringdata_AcpMiscPage.data,
    qt_meta_data_AcpMiscPage,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *AcpMiscPage::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *AcpMiscPage::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_AcpMiscPage.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int AcpMiscPage::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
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
void AcpMiscPage::dimmingChanged(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void AcpMiscPage::lampTestRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void AcpMiscPage::alarmTestRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void AcpMiscPage::returnHomeRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
