#include <jni.h>
#include <android/log.h>
#include <string>
#include <Python.h>

#define LOG_TAG "PyBridge"
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

static const char* kRunner = R"PY(
import sys, io, traceback
_pyide_buf = io.StringIO()
_pyide_old = sys.stdout
sys.stdout = _pyide_buf
try:
    exec(_pyide_code, {"__name__": "__main__"})
except BaseException:
    traceback.print_exc(file=_pyide_buf)
finally:
    sys.stdout = _pyide_old
_pyide_result = _pyide_buf.getvalue()
)PY";

static bool init_python(const char* home, std::string& err) {
    PyConfig config;
    PyConfig_InitIsolatedConfig(&config);
    config.write_bytecode = 0;

    PyStatus st = PyConfig_SetBytesString(&config, &config.home, home);
    if (!PyStatus_Exception(st))
        st = PyConfig_SetBytesString(&config, &config.program_name, "pyide");
    if (!PyStatus_Exception(st))
        st = Py_InitializeFromConfig(&config);

    if (PyStatus_Exception(st)) {
        err = st.err_msg ? st.err_msg : "unknown init error";
        PyConfig_Clear(&config);
        return false;
    }
    PyConfig_Clear(&config);
    PyEval_SaveThread();
    return true;
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_zb_pyide_MainActivity_runPython(JNIEnv* env, jobject, jstring jHome, jstring jCode) {
    const char* home = env->GetStringUTFChars(jHome, nullptr);
    const char* code = env->GetStringUTFChars(jCode, nullptr);
    std::string out;

    static bool inited = false;
    static std::string initErr;
    if (!inited) inited = init_python(home, initErr);

    if (!inited) {
        out = "Python init failed: " + initErr;
        LOGE("%s", out.c_str());
    } else {
        PyGILState_STATE gil = PyGILState_Ensure();
        PyObject* globals = PyDict_New();

        PyObject* c = PyUnicode_FromString(code);
        PyDict_SetItemString(globals, "_pyide_code", c);
        Py_DECREF(c);

        PyObject* r = PyRun_String(kRunner, Py_file_input, globals, globals);
        if (!r) {
            PyErr_Print();
            out = "runner failed (logcat dekho)";
        } else {
            Py_DECREF(r);
            PyObject* res = PyDict_GetItemString(globals, "_pyide_result");
            if (res) out = PyUnicode_AsUTF8(res);
        }
        Py_DECREF(globals);
        PyGILState_Release(gil);
    }

    env->ReleaseStringUTFChars(jHome, home);
    env->ReleaseStringUTFChars(jCode, code);
    return env->NewStringUTF(out.c_str());
}
