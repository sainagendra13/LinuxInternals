A shell written in C that supports:
1) Command execution
2) Background processes (&)
3) Job control (jobs, fg, bg)
4) Signal handling (Ctrl+C, Ctrl+Z)
5) Process group management
6) Terminal control using tcsetpgrp()

This project demonstrates core Linux concepts like:
a)fork()
b)execvp()
c)waitpid()
d)setpgid()
e)tcsetpgrp()
f)Signal handling
g)Process groups
h)Job control

Sample Output:

minishell$ sleep 30 &
[1] 12345 running in background
