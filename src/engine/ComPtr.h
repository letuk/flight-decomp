#ifndef ENGINE_COMPTR_H
#define ENGINE_COMPTR_H

#include <windows.h>

// Engine COM smart pointer (reconstructed). Unlike ATL's CComPtr, the
// destructor clears the pointer after releasing it; the original keeps those
// stores (FlightApp::Run 0x00401f00).
template <class T>
class ComPtr {
public:
    ComPtr() : m_object(NULL) {}
    ~ComPtr()
    {
        if (m_object != NULL) {
            m_object->Release();
            m_object = NULL;
        }
    }

    T** operator&() { return &m_object; }
    T* operator->() const { return m_object; }
    operator T*() const { return m_object; }

private:
    ComPtr(const ComPtr&);
    ComPtr& operator=(const ComPtr&);

    T* m_object;
};

#endif // ENGINE_COMPTR_H
