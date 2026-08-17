#include <stdio.h>
#include <sys/types.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define MAX_INPUT_SIZE 1024
#define MAX_TOKEN_SIZE 64
#define MAX_NUM_TOKENS 64
#define MAXCWD 256
#define MAXBPID 64

int fpid = 0;
/* Splits the string by space and returns the array of tokens
*
*/
char **tokenize(char *line, int *tokenslen)
{
  char **tokens = (char **)malloc(MAX_NUM_TOKENS * sizeof(char *));
  char *token = (char *)malloc(MAX_TOKEN_SIZE * sizeof(char));
  int i, tokenIndex = 0, tokenNo = 0;

  for(i =0; i < strlen(line); i++){

    char readChar = line[i];

    if (readChar == ' ' || readChar == '\n' || readChar == '\t'){
      token[tokenIndex] = '\0';
      if (tokenIndex != 0){
	tokens[tokenNo] = (char*)malloc(MAX_TOKEN_SIZE*sizeof(char));
	strcpy(tokens[tokenNo++], token);
	tokenIndex = 0; 
      }
    } else {
      token[tokenIndex++] = readChar;
    }
  }
 
  free(token);
  *tokenslen = tokenNo;
  tokens[tokenNo] = NULL ;
  return tokens;
}

void sigint_handler(int sig){
	if(fpid!=0){
		printf(" Keyboard Interrupt\n");
		kill(fpid,SIGKILL);
		fpid=0;
	}
}


int main(int argc, char* argv[]) {
	char  line[MAX_INPUT_SIZE];            
	char  **tokens;              
	int i;
	char cwd[MAXCWD];
	int bpids[MAXBPID];
	int tokenslen;
	getcwd(cwd,sizeof(cwd));
	int btop = -1;
	
	signal(SIGINT,sigint_handler);

	while(1) {			
		/* BEGIN: TAKING INPUT */
		bzero(line, sizeof(line));
		printf("%s$: ",cwd);
		scanf("%[^\n]", line);
		getchar();

		//printf("Command entered: %s (remove this debug output later)\n", line);
		/* END: TAKING INPUT */

		line[strlen(line)] = '\n'; //terminate with new line
		tokens = tokenize(line,&tokenslen);
   
       //do whatever you want with the commands, here we just print them
		while(1){
			int bstatus;
			int wpid = waitpid(-1,&bstatus,WNOHANG);
			if(wpid>0){
				int i=0;
				for(;i<=btop;i++){
					if(bpids[i]==wpid){
						bpids[i] = bpids[btop];
						btop--;
						printf("Process %d exited with exit code %d\n",wpid,WEXITSTATUS(bstatus));
						break;
					}
				}
			}
			else{
				break;
			}
		}

		if(tokens[0]!=NULL){
			if(strcmp(tokens[0],"cd")==0){
				if(tokenslen>2){
					printf("Invalid Command\n");
				}
				else{
					int execode = chdir(tokens[1]);
					if(execode!=0){
						perror("");
					}
					else{
						getcwd(cwd,sizeof(cwd));
					}
				}
			}
			else if(strcmp(tokens[0],"exit")==0){
				for(;btop>=0;btop--){
					printf("Killing process %d\n",bpids[btop]);
					kill(bpids[i],SIGKILL);
				}
				printf("Exiting\n");
				exit(0);
			}
			else if(strcmp(tokens[tokenslen-1],"&")==0){
				int cpid = fork();
				if(cpid<0){
					perror("Fork Failed ");
				}
				else if(cpid==0){
					tokens[tokenslen-1] = NULL;
					setpgid(0,0);
					int execode = execvp(tokens[0],tokens);
					if(execode!=0){
						perror("");
						exit(1);
					}
				}
				else {
					btop++;
					bpids[btop] = cpid;
					printf("Background %d\n",cpid);
				}
			}
			else{
				int cpid = fork();
				if(cpid<0){
					perror("Fork Failed ");
				}
				else if(cpid==0){
					int execode = execvp(tokens[0],tokens);
					if(execode!=0){
						perror("");
						exit(1);
					}
				}
				else{
					fpid = cpid;
					int wstatus;
					int wpid = waitpid(cpid,&wstatus,0);
					if(wpid>0){
						printf("Process %d exited with exit code %d\n",wpid,WEXITSTATUS(wstatus));
					}
					else{
						perror("");
					}
					fpid = 0;
				}
			}
		}
		/*for(i=0;tokens[i]!=NULL;i++){
			printf("found token %s (remove this debug output later)\n", tokens[i]);
		}*/
       
		// Freeing the allocated memory	
		for(i=0;tokens[i]!=NULL;i++){
			free(tokens[i]);
		}
		free(tokens);

	}
	return 0;
}
