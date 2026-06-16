/****************************************************************************
** Meta object code from reading C++ file 'ecr_alarm_page.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.13)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../src/ui/ecr_alarm_page.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ecr_alarm_page.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.13. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_EcrAlarmPage_t {
    QByteArrayData data[12];
    char stringdata0[224];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_EcrAlarmPage_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_EcrAlarmPage_t qt_meta_stringdata_EcrAlarmPage = {
    {
QT_MOC_LITERAL(0, 0, 12), // "EcrAlarmPage"
QT_MOC_LITERAL(1, 13, 23), // "acknowledgeAllRequested"
QT_MOC_LITERAL(2, 37, 0), // ""
QT_MOC_LITERAL(3, 38, 23), // "cancelSlowdownRequested"
QT_MOC_LITERAL(4, 62, 23), // "cancelShutdownRequested"
QT_MOC_LITERAL(5, 86, 19), // "returnHomeRequested"
QT_MOC_LITERAL(6, 106, 13), // "retranslateUi"
QT_MOC_LITERAL(7, 120, 18), // "onAlarmListChanged"
QT_MOC_LITERAL(8, 139, 20), // "onAcknowledgeClicked"
QT_MOC_LITERAL(9, 160, 23), // "onCancelSlowdownClicked"
QT_MOC_LITERAL(10, 184, 23), // "onCancelShutdownClicked"
QT_MOC_LITERAL(11, 208, 15) // "onReturnClicked"

    },
    "EcrAlarmPage\0acknowledgeAllRequested\0"
    "\0cancelSlowdownRequested\0"
    "cancelShutdownRequested\0returnHomeRequested\0"
    "retranslateUi\0onAlarmListChanged\0"
    "onAcknowledgeClicked\0onCancelSlowdownClicked\0"
    "onCancelShutdownClicked\0onReturnClicked"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_EcrAlarmPage[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      10,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       4,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   64,    2, 0x06 /* Public */,
       3,    0,   65,    2, 0x06 /* Public */,
       4,    0,   66,    2, 0x06 /* Public */,
       5,    0,   67,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       6,    0,   68,    2, 0x0a /* Public */,
       7,    0,   69,    2, 0x08 /* Private */,
       8,    0,   70,    2, 0x08 /* Private */,
       9,    0,   71,    2, 0x08 /* Private */,
      10,    0,   72,    2, 0x08 /* Private */,
      11,    0,   73,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void EcrAlarmPage::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<EcrAlarmPage *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->acknowledgeAllRequested(); break;
        case 1: _t->cancelSlowdownRequested(); break;
        case 2: _t->cancelShutdownRequested(); break;
        case 3: _t->returnHomeRequested(); break;
        case 4: _t->retranslateUi(); break;
        case 5: _t->onAlarmListChanged(); break;
        case 6: _t->onAcknowledgeClicked(); break;
        case 7: _t->onCancelSlowdownClicked(); break;
        case 8: _t->onCancelShutdownClicked(); break;
        case 9: _t->onReturnClicked(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (EcrAlarmPage::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EcrAlarmPage::acknowledgeAllRequested)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (EcrAlarmPage::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EcrAlarmPage::cancelSlowdownRequested)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (EcrAlarmPage::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EcrAlarmPage::cancelShutdownRequested)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (EcrAlarmPage::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EcrAlarmPage::returnHomeRequested)) {
                *result = 3;
                return;
            }
        }
    }
    (void)_a;
}

QT_INIT_METAOBJECT const QMetaObject EcrAlarmPage::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_EcrAlarmPage.data,
    qt_meta_data_EcrAlarmPage,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *EcrAlarmPage::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *EcrAlarmPage::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_EcrAlarmPage.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int EcrAlarmPage::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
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
    return _id;
}

// SIGNAL 0
void EcrAlarmPage::acknowledgeAllRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void EcrAlarmPage::cancelSlowdownRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void EcrAlarmPage::cancelShutdownRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void EcrAlarmPage::returnHomeRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
