# TP1: Intérprete de comandos - shell

Brenda Carolina Baez –112496–
Conrado Garcia Palau –111775–
Daniel Rodolfo Docampo –112395–
Juan Mateo Vezulla –111337–


## Invocación de comandos

### ¿Cuáles son las diferencias entre la syscall execve(2) y la familia de wrappers proporcionados por la librería estándar de C (libc) exec(3)?
`execve(2)` es la única syscall real, directa al Kernel, con parámetros estrictos (path, argv[], envp[]) mientras que la familia de `exec(3)` son wrappers de libc que te dan interfaces más flexibles según la necesidad (varargs, heredar entorno, pasar un entorno explícito, buscar en $PATH). 
La firma de execve(2) en Linux es:
``` c 
int execve(const char *pathname, char *const argv[], char *const envp[]);
```
Toma explicitamente esos argumentos. No retorna nunca si tiene éxito, unicamente *retorna -1 si hubo error*. 
Los wrappers, en cambio, son más flexibles: por ejemplo las variantes con e (execle, execvpe) permiten pasar un entorno distinto al del proceso, las variantes con p (execvp, execvpe) buscan el ejecutable en los directorios listados en $PATH. Las demás requieren un path específico.
Sin importar la variante, *todas terminan llamando internamente a execve(2) para que el kernel reemplace el proceso*. 


### ¿Puede la llamada a exec(3) fallar? ¿Cómo se comporta la implementación de la shell en ese caso?
Si, `excec(3)` puede fallar por diversas razones (archivo inexistente, formato no ejecutable, falta de permisos). En esos casos, `exec(3)` no reemplaza la imagen del proceso y retorna -1.
En nuestra implementación de la shell, tenemos la siguiente función auxiliar:
```c
auxiliary_exec(struct execcmd *e)
{
    execvp(e->argv[0], e->argv);
#ifndef SHELL_NO_INTERACTIVE
    perror("execvp failed");
#endif
    _exit(1);
}
```
Si `execvp` falla, se imprime un mensaje de error y se llama a _exit(1), lo que asegura que el hijo muera inmediatamente sin volver a ejecutar más código de la shell (proceso padre).

## Redirecciones

### Investigar el significado de 2>&1, explicar cómo funciona su forma general
El significado de 2>&1 es redirigir stderr al mismo lugar donde se está redirigiendo stdout. Dicho de otra manera, hacer que stderr “apunte” al mismo lugar que stdout.
2 = fd de stderr.
\>&fd = redirigir a donde apunta fd.
1 = fd de stdout.

### Mostrar qué sucede con la salida de cat out.txt en el ejemplo.
$ cat out.txt
ls: no se puede acceder a '/noexiste': No existe el archivo o el directorio
/home:
dnl

#### Luego repetirlo, invirtiendo el orden de las redirecciones (es decir, 2>&1 >out.txt). ¿Cambió algo? Compararlo con el comportamiento en bash(1).

Comportamiento en nuestra shell:
\$ ls -C /home /noexiste 2>&1 >out.txt   
	Program: [ls -C /home /noexiste 2>&1 >out.txt] exited, status: 2 
 (/home/dnl) 
\$ cat out.txt
ls: no se puede acceder a '/noexiste': No existe el archivo o el directorio
/home:
dnl
	Program: [cat out.txt] exited, status: 0 
En nuestra shell no hubo cambios respecto de la prueba anterior.
Comportamiento en bash(1):
dnl@dnl-notebook:~/Escritorio/SisOps/sisop_2025b_g31/shell\$ ls -C /home /noexiste 2>&1 >out.txt
ls: no se puede acceder a '/noexiste': No existe el archivo o el directorio
dnl@dnl-notebook:~/Escritorio/SisOps/sisop_2025b_g31/shell\$ cat out.txt
/home:
dnl

En bash(1) si notamos un cambio en la salida del programa y también en la salida de ‘cat out.txt’. Esto ocurre porque en bash(1) el orden importa porque las redirecciones se procesan de izquierda a derecha: 

\>out.txt 2>&1
Primero: stdout => archivo
Después: stderr => donde apunta stdout (archivo)

2>&1 >out.txt
Primero: stderr => donde apunta stdout (terminal)
Después: stdout => archivo (pero stderr ya apunta a la terminal)


## Pipes
### Investigar qué ocurre con el exit code reportado por la shell si se ejecuta un pipe:
#### ¿Cambia en algo?
En bash(1), el exit code es el exit code del ultimo programa concatenado por los pipes, haya fallado o no. Si uno de los programas de la cadena falla, se devuelve el exit code del ultimo programa.

Por ejemplo, si se concatenan 3 programas, y falla solamente el segundo, el exit code es de exito, porque el 3er programa no fallo.

En nuestra shell, cuando todos los programas finalizan correctamente, la shell devuelve exit code success 0. En caso de que alguno de los programas falle, tambien devuelve exit code 0, pero imprime un mensaje de error.
#### ¿Qué ocurre si, en un pipe, alguno de los comandos falla? Mostrar evidencia (e.g. salidas de terminal) de este comportamiento usando bash. Comparar con su implementación.
* En bash(1) un pipe donde funcionan ambos comandos:
dnl@dnl-notebook:~/Escritorio/SisOps/sisop_2025b_g31/shell\$ echo "hello" | cat
hello
dnl@dnl-notebook:~/Escritorio/SisOps/sisop_2025b_g31/shell\$ echo \$?
0
* Uno donde el último no funciona:
dnl@dnl-notebook:~/Escritorio/SisOps/sisop_2025b_g31/shell\$ ls -l | no existe
no: no se encontró la orden
dnl@dnl-notebook:~/Escritorio/SisOps/sisop_2025b_g31/shell\$ echo \$?
127
* Uno donde falla un comando pero no es el último:
dnl@dnl-notebook:~/Escritorio/SisOps/sisop_2025b_g31/shell\$ ls -l | no existe | cat
no: no se encontró la orden
dnl@dnl-notebook:~/Escritorio/SisOps/sisop_2025b_g31/shell\$ echo \$?
0

* En nuestra shell un pipe donde funcionan ambos comandos:
 (/home/dnl) 
\$ echo "hello" | cat
"hello"
==> terminado: PID=95101
 (/home/dnl) 
\$ echo \$?
0

* Uno donde el último comando no funciona:
 (/home/dnl) 
\$ ls -l | no existe
execvp failed: No such file or directory
==> terminado: PID=95562
 (/home/dnl) 
\$ echo \$? 
0
	Program: [echo $?] exited, status: 0 
* Uno donde falla un comando pero no es el último: 
 (/home/dnl) 
\$ ls -l | no existe | cat
execvp failed: No such file or directory
==> terminado: PID=95866
 (/home/dnl) 
\$ echo \$?
0
	Program: [echo $?] exited, status: 0 
    








## Variables de entorno

### ¿Por qué es necesario hacerlo luego de la llamada a fork(2)?
Esto se debe a que nuestro objetivo es que las variables sean temporales. Hacer los cambios antes del fork generaría que la variable sea visible para todos los programas ejecutados por el shell padre. En cambio si se hace después del fork los cambios sólo afectarán al proceso hijo, manteniendo el entorno de la shell intacto.

### En algunos de los wrappers de la familia de funciones de exec(3) (las que finalizan con la letra e), se les puede pasar un tercer argumento (o una lista de argumentos dependiendo del caso), con nuevas variables de entorno para la ejecución de ese proceso. Supongamos, entonces, que en vez de utilizar setenv(3) por cada una de las variables, se guardan en un arreglo y se lo coloca en el tercer argumento de una de las funciones de exec(3).
¿El comportamiento resultante es el mismo que el primer caso? Explicar qué sucede y porqué.
Describir brevemente (sin implementar) una posible implementación para que el comportamiento sea el mismo.
1- Lo que resulta no es lo mismo que el primer caso, esta diferencia se debe principalmente al manejo de entornos. Con las funciones execve o execle el proceso hijo recibe un arreglo de variables pasado en envp y ninguna más. En cambio con setenv se recibe el entorno original más las variables temporales agregadas.

2- La idea para hacer que  el comportamiento sea el mismo sería que se copie el entorno actual en una variable, luego de eso agregar o reemplazar en esa copia las variables temporarias. Todo esto sería el último argumento de execve o execle. Con esto tendríamos acceso a todas las variables.

### Investigar al menos otras tres variables mágicas estándar, y describir su propósito.

Incluir un ejemplo de su uso en bash (u otra terminal similar).

Algunos variables mágicas estándar son:
\$0. Cuando se ejecuta un script la variable mágica contiene el nombre con el que se lo invocó.
\$_. Esta variable mágica devuelve el último argumento del comando anterior.
\$$. De los más usados, esta variable mágica contiene el PID (Process ID) de la shell que se está ejecutando.


## Comandos built-in

### ¿Entre cd y pwd, alguno de los dos se podría implementar sin necesidad de ser built-in? ¿Por qué? ¿Si la respuesta es sí, cuál es el motivo, entonces, de hacerlo como built-in? (para esta última pregunta pensar en los built-in como true y false)
Entre cd y pwd, el único que realmente podría existir sin ser builtin es pwd. Al final lo único que hace es mostrar el directorio en el que estás, algo que ya se puede hacer con el binario /bin/pwd o con cualquier programa que use getcwd(). Como no cambia nada del entorno de la shell, no es necesario que viva dentro del mismo proceso.
cd en cambio si o si tiene que ser builtin, porque tiene que cambiar el directorio de trabajo de la propia shell. Si se implementa como un programa aparte, ese cambio pasaría solo en el proceso hijo y al volver al prompt no quedaría nada, o sea, no serviría.
Y si pwd puede estar afuera, por que igual se lo suele poner como builtin? Sobre todo por velocidad: al resolverlo en la misma shell te evitas arrancar otro proceso, lo que hace que sea más rápido y con menos gasto. Además queda todo más prolijo y consistente con los demás comandos básicos de la shell.



## Procesos en segundo plano


### ¿Por qué es necesario el uso de señales?
El uso de señales es necesario para manejar procesos en segundo plano y responder a eventos sin estar consultando constantemente. Con *sigaction* se registran handlers que se ejecutan al recibir señales como *SIGCHLD* (cuando un hijo termina) o *SIGINT* (interrupción con Ctrl+C). Esto permite controlar la finalización y limpieza de procesos de manera eficiente. Aunque existen alternativas como waitpid con *WNOHANG*, las señales ofrecen un mecanismo más simple y directo.


## Explicar detalladamente el mecanismo completo utilizado
La shell maneja procesos en segundo plano usando la señal *SIGCHLD*, que el kernel envía cuando un proceso hijo termina. Para ello, definimos un manejador de señal (la función `sigchld_handler`) que llama a waitpid en modo no bloqueante y recoge el estado de los procesos finalizados, evitando que queden como _zombies_.
La shell también imprime un mensaje indicando qué proceso terminó, de esa forma, puede seguir aceptando comandos mientras controla la finalización de procesos en segundo plano.

