#include "PythonUtils.h"

#include <Python.h>



namespace app
{

	namespace PythonUtils
	{


		// Thank you ChatGPT.
		string GetPythonError()
		{
			PyObject* ptype = nullptr, * pvalue = nullptr, * ptrace = nullptr;
			PyErr_Fetch(&ptype, &pvalue, &ptrace);
			if (!ptype && !pvalue) return {};
			PyErr_NormalizeException(&ptype, &pvalue, &ptrace);

			std::string out;

			PyObject* tbmod = PyImport_ImportModule("traceback");
			if (tbmod) 
			{
				PyObject* fmt = PyObject_GetAttrString(tbmod, "format_exception");
				if (fmt) 
				{
					PyObject* lst = PyObject_CallFunctionObjArgs(fmt,
						ptype ? ptype : Py_None,
						pvalue ? pvalue : Py_None,
						ptrace ? ptrace : Py_None,
						nullptr);
					if (lst) 
					{
						PyObject* empty = PyUnicode_FromString("");
						if (empty) 
						{
							PyObject* joined = PyUnicode_Join(empty, lst);
							if (joined && PyUnicode_Check(joined)) 
							{
								if (const char* s = PyUnicode_AsUTF8(joined)) out.assign(s);
							}
							Py_XDECREF(joined);
							Py_DECREF(empty);
						}
						Py_DECREF(lst);
					}
					Py_DECREF(fmt);
				}
				Py_DECREF(tbmod);
			}

			if (out.empty() && pvalue) 
			{
				PyObject* s = PyObject_Str(pvalue);
				if (s) { if (const char* cs = PyUnicode_AsUTF8(s)) out.assign(cs); Py_DECREF(s); }
			}

			Py_XDECREF(ptype);
			Py_XDECREF(pvalue);
			Py_XDECREF(ptrace);
			return out;
		}

	}; // End of namespace PythonUtils.

}; // End of namespace app.