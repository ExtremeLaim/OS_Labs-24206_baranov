#include <stdio.h>
#include <stdlib.h>
#include <dlfcn.h>
#include "./dynamic_runtime_lib/dynamic_runtime_hello.h"

typedef void (*hello_from_dyn_runtime_lib_func)(void);

int main(void)
{
	void *handle = dlopen("./dynamic_runtime_lib/dynamic_runtime_lib.so", RTLD_LAZY | RTLD_GLOBAL);
	char *error = dlerror();
	if(!handle)
	{
		fprintf(stderr, "Load lib error: %s\n", error);
		exit(0);
	}

	hello_from_dyn_runtime_lib_func hello = (hello_from_dyn_runtime_lib_func) dlsym(handle, "hello_from_dyn_runtime_lib");
	error = dlerror();
	if(error != NULL)
	{
		fprintf(stderr, "Ошибка получения символа hello: %s\n", error);
		dlclose(handle);
		exit(0);
	}
	
	hello();

	dlclose(handle);	
	return 0;
}
