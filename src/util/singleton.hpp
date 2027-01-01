#pragma once

// QML singletons that C++ also reaches through instance(). The engine gets
// the same object and never owns it.

#include <QJSEngine>
#include <QQmlEngine>

#define ATLAS_SINGLETON(Type)                                          \
public:                                                                \
    static Type* instance() {                                          \
        static Type* object = new Type();                              \
        return object;                                                 \
    }                                                                  \
    static Type* create(QQmlEngine*, QJSEngine*) {                     \
        auto* object = instance();                                     \
        QJSEngine::setObjectOwnership(object, QJSEngine::CppOwnership); \
        return object;                                                 \
    }                                                                  \
                                                                       \
private:
