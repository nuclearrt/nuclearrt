#include "ObjectFactory.h"

{{ OBJECT_INFO_FUNCTIONS_DEFINITIONS }}

ObjectInstance* ObjectFactory::CreateInstance(unsigned int handle) {
    ObjectInstance* (*create)() = nullptr;
    switch (handle) {
        {{ OBJECT_INFO_CASES }}
        default:
            return nullptr;
    }
    return create();
}

{{ OBJECT_INFO_FUNCTIONS }}