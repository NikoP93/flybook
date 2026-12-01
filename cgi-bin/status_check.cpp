#include <iostream>
#include <string>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <sys/wait.h>
#include <sstream>
#include <vector>
using namespace std;

int main () {
   cout << "Content-type:text/html\r\n\r\n" << endl;

   char *value = getenv("QUERY_STRING");
   if (!value || strlen(value) == 0) {
      return 1;
   }
   string search_term(value);

   int pipefd[2];
   if (pipe(pipefd) == -1) {
      return 1;
   }

   pid_t pid = fork();
   if (pid == -1) {
      close(pipefd[0]);
      close(pipefd[1]);
      return 1;
   }

   if (pid == 0) {
      close(pipefd[0]);
      dup2(pipefd[1], STDOUT_FILENO);
      close(pipefd[1]);

      char *args[] = {(char *)"ps", (char *)"-eo", (char *)"lstart,cmd", NULL};
      execvp("ps", args);
      _exit(1);
   }

   close(pipefd[1]);

   string output;
   char buf[4096];
   ssize_t n;
   while ((n = read(pipefd[0], buf, sizeof(buf) - 1)) > 0) {
      buf[n] = '\0';
      output += buf;
   }
   close(pipefd[0]);
   waitpid(pid, NULL, 0);

   istringstream stream(output);
   string line;
   while (getline(stream, line)) {
      if (line.find(search_term) != string::npos && line.find("grep") == string::npos) {
         istringstream ls(line);
         vector<string> fields;
         string field;
         while (ls >> field) {
            fields.push_back(field);
         }
         if (fields.size() >= 5) {
            cout << fields[0] << " " << fields[2] << " " << fields[1] << " " << fields[4] << " " << fields[3];
         }
         break;
      }
   }

   return 0;
}
