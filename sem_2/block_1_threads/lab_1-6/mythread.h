/*
1.6. Разработать собственную функцию для создания ядерных потоков - аналог
pthread_create():
int mythread_create(mythread_t thread, void *(start_routine), void *arg);
Функция должна возвращать успех-неуспех.
Оформите реализацию в виде библиотеки.
*/

typedef struct mythread
{

} mythread_t;

int mythread_create(mythread_t thread, void *(start_routine), void *arg);

void mythread_exit(void *retval);

int mythread_join(mythread_t thread, void **retval);