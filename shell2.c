#include  <stdio.h>
#include  <sys/types.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define MAX_INPUT_SIZE 1024
#define MAX_TOKEN_SIZE 64
#define MAX_NUM_TOKENS 64
#define MAXCWD 256

int tokenslen;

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
  tokens[tokenNo] = NULL ;
  *tokenslen = tokenNo;
  return tokens;
}


int main(int argc, char* argv[]) {
	char  line[MAX_INPUT_SIZE];            
	char  **tokens;              
	int i;
	char cwd[MAXCWD];
	getcwd(cwd,sizeof(cwd));	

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
   		while(1){
			int bstatus;
			int bpid = waitpid(-1,&bstatus,WNOHANG);
			if(bpid>0){
				printf("Background process %d exited with exit status %d\n",bpid,WEXITSTATUS(bstatus));
			}
			else{
				break;
			}
		}
       //do whatever you want with the commands, here we just print them
       		if(tokens[0]!=NULL){
			if(strcmp(tokens[0],"cd")==0){
				if(tokenslen<=2){
					int ret = chdir(tokens[1]);
					if(ret!=0){
						perror("Error");
					}
					else{
						getcwd(cwd,sizeof(cwd));
					}
				}
				else{
					printf("Invalid command\n");
				}
			}
			else if(strcmp(tokens[tokenslen-1],"&")==0){
				int cpid = fork();
				if(cpid<0){
					perror("Fork Failed");
				}
				else if(cpid==0){
					tokens[tokenslen-1] = NULL;
					int execode = execvp(tokens[0],tokens);
					if(execode!=0){
						perror("");
						exit(1);
					}
				}
				else{
					printf("Background %d\n",cpid);
				}
			}
			else{
				int cpid = fork();
				if(cpid<0){
					perror("Fork Error");
				}
				else if(cpid==0){
					int execode = execvp(tokens[0],tokens);
					if(execode!=0){
						perror("");
						exit(1);
					}
				}
				else{
					int wstatus;
					int ws = waitpid(cpid,&wstatus,0);
					printf("Command id %d exited with exit status %d\n",ws,WEXITSTATUS(wstatus));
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
