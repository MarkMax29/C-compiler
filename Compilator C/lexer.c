#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include "lexer.h"
#include "utils.h"

Token *tokens;	// single linked list of tokens
Token *lastTk;		// the last token in list

int line=1;		// the current line in the input file

// adds a token to the end of the tokens list and returns it
// sets its code and line
Token *addTk(int code){
	Token *tk=safeAlloc(sizeof(Token));
	tk->code=code;
	tk->line=line;
	tk->next=NULL;
	if(lastTk){
		lastTk->next=tk;
		}else{
		tokens=tk;
		}
	lastTk=tk;
	return tk;
	}
//extrag un substring de la [begin,end) ,il bag intr-un buffer care este alocat dinamic cu functia safeAlloc si pun terminatorul de sir '\0'
char *extract(const char *begin,const char *end)
{
	size_t n=(size_t)(end-begin);
	char *sir=safeAlloc(n+1);
	memcpy(sir,begin,n);
	sir[n]='\0';
	return sir;
}

char *extractSTRING(const char *begin,const char *end)
{
	size_t len=(size_t)(end-begin);
	char *buff=safeAlloc(len+1);
	char *p=buff;//pentru a construi bufferul pentru sirul de caract
	const char *in=begin;//parcurge sirul efectiv
	while(in<end)
	{
		//pentru partea a doua din regex
		if(*in=='\\')
		{
			in++;
			switch(*in)
			{
				case 'a': 
					*p='\a';
					p++;
					break;
				case 'b':
					*p='\b';
					p++;
					break;
				case 'f':
					*p='\f';
					p++;
					break;
				case 'v':
					*p='\v';
					p++;
					break;
				case 'n':
					*p='\n';
					p++;
					break;
				case 'r':
					*p='\r';
					p++;
					break;
				case 't':
					*p='\t';
					p++;
					break;
				case '\\':
					*p='\\';
					p++;
					break;
				case '"':
					*p='"';
					p++;
					break;
				case '\'':
					*p='\'';
					p++;
					break;
				case '0':
					*p='\0';
					p++;
					break;
				default: err("secventa escape invalida in string: \\%c",*in);
			}
		}
		else
		{
			*p=*in;
			p++;
		}
		in++;
	}
	*p='\0';

	return buff;
}


Token *tokenize(const char *pch){
	const char *start;
	Token *tk;
	// reset token list for each tokenize call
	tokens = lastTk = NULL;
	for(;;)
	{
		switch(*pch){
			case ' ':
				pch++;
				break;
			case '\t':
				pch++;
				break;
			case '\r':		// handles different kinds of newlines (Windows: \r\n, Linux: \n, MacOS, OS X: \r or \n)
				if(pch[1]=='\n')
					pch++;
				line++;
				pch++;
				break;
				// fallthrough to \n
			case '\n':
				line++;
				pch++;
				break;

			// delimitatori		
			case '\0':
				addTk(END);
				return tokens;
			case ',':
				addTk(COMMA);
				pch++;
				break;
			case ';':
				addTk(SEMICOLON);
				pch++;
				break;
			case '(':
				addTk(LPAR);
				pch++;
				break;
			case ')':
				addTk(RPAR);
				pch++;
				break;
			 case '[':
                addTk(LBRACKET);
                pch++;
                break;

            case ']':
                addTk(RBRACKET);
                pch++;
                break;

            case '{':
                addTk(LACC);
                pch++;
                break;

            case '}':
                addTk(RACC);
                pch++;
                break;

			//operatori simpli sau compusi
			case '+':
				addTk(ADD);
				pch++;
				break;
			case '-':
				addTk(SUB);
				pch++;
				break;

			case '*':
				addTk(MUL);
				pch++;
				break;

			case '.':
				addTk(DOT);
				pch++;
				break;

			case '/':
				if(pch[1]=='/')//cazul de comentariu 
				{
					pch+=2;
					while(*pch!='\n' && *pch !='\r' && *pch!='\0')
					{
						pch++;
					}
				}
				else
				{
					addTk(DIV);
					pch++;
				}
				break;
			
			case '&':
				if(pch[1]=='&')
				{
					addTk(AND);
					pch+=2;
				}
				else
				{
					err("invalid char: %c (%d)",*pch,*pch);
				}
				break;
			
			case '|':
				if(pch[1]=='|')
				{
					addTk(OR);
					pch+=2;
				}
				else
				{
					err("invalid char: %c (%d)",*pch,*pch);
				}
				break;
			case '!':
				if(pch[1]=='=')
				{
					addTk(NOTEQ);
					pch+=2;
				}
				else{
                	addTk(NOT);
                	pch++;
				}
                break;
            case '=':
                if(pch[1] == '='){
                    addTk(EQUAL);
                    pch += 2;
                }else{
                    addTk(ASSIGN);
                    pch++;
                }
                break;
			case '<':
				if(pch[1]=='=')
				{
					addTk(LESSEQ);
					pch+=2;
				}
				else
				{
					addTk(LESS);
					pch++;
				}
				break;
			case '>':
				if(pch[1]=='=')
				{
					addTk(GREATEREQ);
					pch+=2;
				}
				else
				{
					addTk(GREATER);
					pch++;
				}
				break;

			//CONSTANT CHAR 
			case '\'':
				pch++;
				if(*pch=='\\')
				{
					pch++;
					char caract;
					switch(*pch)
					{
						case 'a':
							caract='\a';
							break;
						case 'b':
							caract='\b';
							break;
						case 'f':
							caract='\f';
							break;
						case 'v':
							caract='\v';
							break;
						case 'n':
							caract='\n';
							break;
						case 'r':
							caract='\r';
							break;
						case 't':
							caract='\t';
							break;
						case '\\':
							caract='\\';
							break;
						case '\'':
							caract='\'';
							break;
						case '"':
    						caract='\"';
    						break;
						case '0':
							caract='\0';
							break;
						default :err("secventa escape din Constanta CHAR invalida: \\%c",*pch);
					}
					pch++;
					if(*pch!='\'')
						err("Lipseste ' pentru inchiderea caracterului escape");
					pch++;
					tk=addTk(CHAR);
					tk->c=caract;
				}
				else if(*pch!='\'' && *pch!='\0' && *pch!='\n')
				{
					tk=addTk(CHAR);
					tk->c=*pch;
					pch++;
					if(*pch!='\'')
						err("Lipseste ' pentru inchiderea caracterului");
					pch++;
				}
				else
				{
					err("CHAR invalid sau gol");
				}
			    break;
			
			//CONSTANTA STRING

			case '"':
				pch++;
				start=pch;//pentru a salva adresa primului caracter efectiv dupa "
				while(*pch!='"' && *pch!='\0' && *pch!='\n')
				{
					if(*pch =='\\')
						pch++;
					pch++;
				}
				if(*pch!='"')
					err("lipseste ghilemelele de inchidere \" ");
				tk=addTk(STRING);
				tk->text=extractSTRING(start,pch);
				pch++;
				break;
			
			default:
				// identificatori si cuvinte cheie
				if(isalpha(*pch) || *pch == '_'){
					start = pch;
					pch++;
					while(isalnum(*pch) || *pch == '_') pch++;
					char *text = extract(start, pch);
					//for keywords
					if(strcmp(text, "char") == 0){ addTk(TYPE_CHAR); free(text); }
					else if(strcmp(text, "double") == 0){ addTk(TYPE_DOUBLE); free(text); }
					else if(strcmp(text, "else") == 0){ addTk(ELSE); free(text); }
					else if(strcmp(text, "if") == 0){ addTk(IF); free(text); }
					else if(strcmp(text, "int") == 0){ addTk(TYPE_INT); free(text); }
					else if(strcmp(text, "return") == 0){ addTk(RETURN); free(text); }
					else if(strcmp(text, "struct") == 0){ addTk(STRUCT); free(text); }
					else if(strcmp(text, "void") == 0){ addTk(VOID); free(text); }
					else if(strcmp(text, "while") == 0){ addTk(WHILE); free(text); }
					else{ tk = addTk(ID); tk->text = text; }
				}
				//CONSTANTA INT si DOUBLE
				//practic aici verific mai intai daca e DOUBLE si daca nu atunci automat e INT si apelez functia de extract pe INT
				else if(isdigit(*pch))
				{
					int isReal = 0;
					start = pch;
					while(isdigit(*pch)) 
						pch++;
					// partea fractionara daca a gasit un caract care nu e cifra adica "."
					if(*pch == '.' && isdigit(pch[1]))
					{
						isReal = 1;
						pch++; // skip '.'
						while(isdigit(*pch)) 
							pch++;
					}
					// exponent: e[+-]?digits or E[+-]?digits
					if(*pch == 'e' || *pch == 'E')
					{
						const char *q = pch + 1;
						if(*q == '+' || *q == '-') 
							q++;
						if(!isdigit(*q)) 
							err("invalid exponent in numeric constant");
						isReal = 1;
						pch = q;
						while(isdigit(*pch)) 
							pch++;
					}
					char *text = extract(start, pch);
					if(isReal)
					{ 
						tk = addTk(DOUBLE); 
						tk->d = strtod(text, NULL); 
					}
					else
					{ 
						tk = addTk(INT); 
						tk->i = (int)strtol(text, NULL, 10); 
					}
					free(text);
				}
				else {
					err("invalid char: %c (%d)", *pch, *pch);
					pch++;//avansez ca sa nu mai repet acelas caract
				}
				
		}
	}
return tokens;
}
void showTokens(const Token *tokens)
{
	const char *cod[]={"ID",
		"TYPE_CHAR","TYPE_DOUBLE","ELSE","IF","TYPE_INT","RETURN","STRUCT","VOID","WHILE",
		"INT","DOUBLE","CHAR","STRING",
		"COMMA","SEMICOLON","LPAR","RPAR","LBRACKET","RBRACKET","LACC","RACC","END",
		"ADD","SUB","MUL","DIV","DOT","AND","OR","NOT","ASSIGN","EQUAL","NOTEQ","LESS","LESSEQ","GREATER","GREATEREQ"
	};
	for(const Token *tk=tokens;tk;tk=tk->next)
	{
		printf("%d\t%s",tk->line,cod[tk->code]);

		switch(tk->code)
		{
			case ID:
				printf(":%s", tk->text);
				break;
			case STRING:
				printf(":%s",tk->text);
				break;
			case INT:
				printf(":%d",tk->i);
				break;
			case DOUBLE:
				printf(":%.2f",tk->d);
				break;
			case CHAR:
				printf(":%c",tk->c);
				break;
			default: break;
			
		}
		printf("\n");
	}
}
