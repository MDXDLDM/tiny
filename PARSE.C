/****************************************************/
/* File: parse.c                                    */
/* The parser implementation for the TINY compiler  */
/* Compiler Construction: Principles and Practice   */
/* Kenneth C. Louden                                */
/****************************************************/

#include "globals.h"
#include "util.h"
#include "scan.h"
#include "parse.h"

static TokenType token; /* holds current token */
TokenType preToken;
long long depth=0;
/* function prototypes for recursive calls */
static TreeNode * stmt_sequence(void);
static TreeNode * statement(void);
static TreeNode * if_stmt(void);
static TreeNode * repeat_stmt(void);
static TreeNode * assign_stmt(void);
static TreeNode * read_stmt(void);
static TreeNode * write_stmt(void);
static TreeNode * exp(void);
static TreeNode * simple_exp(void);
static TreeNode * term(void);
static TreeNode * factor(void);
static TreeNode * define_stmt(void);
static treeNode * arr_stmt(void);

static void syntaxError(char * message)
{ fprintf(listing,"\n>>> ");
  fprintf(listing,"Syntax error at line %d: %s",lineno,message);
  Error = TRUE;
}

static void match(TokenType expected)
{ if (token == expected){
	preToken=token;
	token = getToken();
} 
  else {
    syntaxError("unexpected token -> ");
    printToken(token,tokenString);
    fprintf(listing,"      ");
  }
}

TreeNode * stmt_sequence(void)
{ TreeNode * t = statement();
  TreeNode * p = t;
  while ((token!=ENDFILE) && (token!=END) &&
         (token!=ELSE) && (token!=UNTIL))
  { TreeNode * q;
    match(SEMI);
    q = statement();
    if (q!=NULL) {
      if (t==NULL) t = p = q;
      else /* now p cannot be NULL either */
      { p->sibling = q;
        p = q;
      }
    }
  }
  return t;
}

TreeNode * statement(void)
{ TreeNode * t = NULL;
  switch (token) {
    case IF : t = if_stmt(); break;
    case REPEAT : t = repeat_stmt(); break;
    case ID : t = assign_stmt(); break;
    case READ : t = read_stmt(); break;
    case WRITE : t = write_stmt(); break;
	  //
  case INT :t=define_stmt();break;
  case ARR :t=arr_stmt();break;
    default : syntaxError("unexpected token -> ");
              printToken(token,tokenString);
              token = getToken();
              break;
  } /* end case */
  return t;
}

TreeNode * if_stmt(void)
{ TreeNode * t = newStmtNode(IfK);
  match(IF);
  if (t!=NULL) t->child[0] = exp();
  match(THEN);
  if (t!=NULL) t->child[1] = stmt_sequence();
  if (token==ELSE) {
    match(ELSE);
    if (t!=NULL) t->child[2] = stmt_sequence();
  }
  match(END);
  return t;
}

TreeNode * repeat_stmt(void)
{ TreeNode * t = newStmtNode(RepeatK);
  match(REPEAT);
  if (t!=NULL) t->child[0] = stmt_sequence();
  match(UNTIL);
  if (t!=NULL) t->child[1] = exp();
  return t;
}

TreeNode * assign_stmt(void)
{ TreeNode * t = newStmtNode(AssignK);
  if ((t!=NULL) && (token==ID))
    t->attr.name = copyString(tokenString);
  match(ID);
  match(ASSIGN);
	
  if (t!=NULL) t->child[0] = factor();
  return t;
}

TreeNode * read_stmt(void)
{ TreeNode * t = newStmtNode(ReadK);
  match(READ);
  if ((t!=NULL) && (token==ID))
    t->attr.name = copyString(tokenString);
  match(ID);
  return t;
}

TreeNode * write_stmt(void)
{ TreeNode * t = newStmtNode(WriteK);
  match(WRITE);
  if (t!=NULL) t->child[0] = exp();
  return t;
}

TreeNode * define_stmt(void){
	
	TreeNode * t =newStmtNode(IntK);
	
	match(INT);
	//printf("in");
	if ((t!=NULL) && (token==ID)){
		if(strchr(tokenString,',')!=NULL){
			int lastindex=0;int startindex=0;
			TreeNode * current =t;
			while(lastindex<strlen(tokenString)){
				if(tokenString[lastindex]!=','){
					lastindex++;
					if(lastindex<strlen(tokenString)){
						continue;
					}
				}
				//
//				printf("one node\n");
				int substr_len = lastindex - startindex;
				// 动态分配内存给name（+1存放结束符）
				char* name = (char*)malloc(substr_len + 1);
				if (!name) {
					// 处理内存分配失败
					fprintf(stderr, "Memory allocation error\n");
					exit(1);
				}
				// 拷贝子字符串内容
				strncpy(name, &tokenString[startindex], substr_len);
				name[substr_len] = '\0'; 
				current->attr.name=name;
				lastindex++;
				while(tokenString[lastindex]==','){
					lastindex++;
				}
				startindex=lastindex;
				if(startindex<strlen(tokenString)){
					TreeNode * thisnode = newStmtNode(IntK);
					current->child[0]=thisnode;
					current=thisnode;
				}
			}
		}else{
			t->attr.name=copyString(tokenString);
		}
	}
	match(ID);
	if(token==ASSIGN){
		match(ASSIGN);
		t->child[0] = factor();
	}
	return t;
}

TreeNode * arr_stmt(void){
	TreeNode * t =newStmtNode(ArrK);
	match(ARR);
	if(t!=NULL&&token==ID){
		t->attr.name=copyString(tokenString);
		match(ID);
	}
	return t;
}

TreeNode * exp(void)
{ TreeNode * t = simple_exp();
  if ((token==LT)||(token==GT)||(token==EQ)||(token==GE)||(token==LE)) {
	  depth++;
    TreeNode * p = newExpNode(OpK);
    if (p!=NULL) {
      p->child[0] = t;
      p->attr.op = token;
      t = p;
    }
    match(token);
    if (t!=NULL)
      t->child[1] = simple_exp();
  }
  return t;
}

TreeNode * simple_exp(void)
{ TreeNode * t = term();
	//处理PP
	//由于无右操作数故不和+-一起处理term()
	if(token==PP){
		TreeNode * p = newExpNode(OpK);
		if (p!=NULL) {
			p->child[0] = t;
			p->attr.op = PP;
			t = p;
			match(PP);
		}
	}
  while ((token==PLUS)||(token==MINUS))
  { TreeNode * p = newExpNode(OpK);
	  depth++;
    if (p!=NULL) {
      p->child[0] = t;
      p->attr.op = token;
      t = p;
      match(token);
      t->child[1] = term();
    }
  }
  return t;
}

TreeNode * term(void)
{ TreeNode * t = factor();
  while ((token==TIMES)||(token==OVER))
  { TreeNode * p = newExpNode(OpK);
	  depth++;
    if (p!=NULL) {
      p->child[0] = t;
      p->attr.op = token;
      t = p;
      match(token);
      p->child[1] = factor();
    }
  }
  return t;
}

TreeNode * factor(void)
{ TreeNode * t = NULL;
	//printf("num");
	depth++;
  switch (token) {
    case NUM :
      t = newExpNode(ConstK);
      if ((t!=NULL) && (token==NUM)){
		  t->attr.val = atoi(tokenString);
		  printf("%d\n",t->attr.name);
	  }
      match(NUM);
      break;
    case ID :
      t = newExpNode(IdK);
      if ((t!=NULL) && (token==ID))
        t->attr.name = copyString(tokenString);
      match(ID);
      break;
    case LPAREN :
	  depth=0;
      match(LPAREN);
      t = exp();
      match(RPAREN);
	  if(token==PP){
		  match(PP);
		  if(depth!=2){
			  syntaxError("unexpected PP");
		  }
	  }
      break;
    default:
      syntaxError("unexpected token -> ");
      printToken(token,tokenString);
      token = getToken();
      break;
    }
  return t;
}

/****************************************/
/* the primary function of the parser   */
/****************************************/
/* Function parse returns the newly 
 * constructed syntax tree
 */
TreeNode * parse(void)
{ TreeNode * t;
  token = getToken();
  t = stmt_sequence();
  if (token!=ENDFILE)
    syntaxError("Code ends before file\n");
  return t;
}
