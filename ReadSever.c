#include "my.h"
#define REGISTER 1
#define LOGIN 2
#define BOOKLIST 3
#define BOOKDETAIL 4
#define BOOKSEARCH 5
#define CHAPTER 6
#define PROCHAPTER 7
#define NEXTCHAPTER 8
#define SAVEREADPRO 9
#define READHIS 10
#define STARTREAD 11
#define PUTBOOK 12
#define GETBOOK 13
typedef struct
{
	int type;
	char username[30];
	char passwd[30];
	int bookid;
	char bookname[20];
	char bookauthor[20];
	char bookintro[200];
	char bookcontent[500];
	int chapterid;
	char chaptertitle[20];
	int readpos;
	char path[50];
	int status;
}MSG;
int PublicID;
sqlite3 *db = NULL;
void mySqlite3Exec(sqlite3 *db,const char *sql)
{
	int ret;
	char *errmsg;
	ret = sqlite3_exec(db,sql,NULL, NULL,&errmsg);
	if(ret!=0)
	{
		printf("%s\n",errmsg);
		exit(-1);
	}
}
int mySqlite3Gettable(sqlite3 *db,const char *sql)
{
	int ret;
	int row,column;
	char *errmsg = NULL;
	char **p = NULL;
	ret = sqlite3_get_table(db,sql,&p,&row,&column,&errmsg);
	if(ret==-1)
	{
		printf("sqlite3_get_table fail\n");
		exit(-1);
	}
	return row;
}
void doRegister(MSG *p,int newsockfd)
{
	char sql[200] = {0};
	sprintf(sql,"select * from user_info where username = '%s';",p->username);
	int row = mySqlite3Gettable(db,sql);
	if(row != 0)
	{
		p->status = -1;
	}
	else if(row==0)
	{
		sprintf(sql,"insert into user_info values('%s','%s');",p->username,p->passwd);
		mySqlite3Exec(db,sql);
		p->status = 1;
	}
	send(newsockfd,p,sizeof(*p),0);
}
void doLogin(MSG *p,int newsockfd)
{
	char sql[200] = {0};
	sprintf(sql,"select * from user_info where username = '%s' and passwd = '%s';",p->username,p->passwd);
	int ret = mySqlite3Gettable(db,sql);
	if(ret != 0)
	{
		p->status = 1;
	}
	else if(ret == 0)
	{
		memset(sql,0,sizeof(sql));
		sprintf(sql,"select * from user_info where username = '%s';",p->username);
		int retn = mySqlite3Gettable(db,sql);
		if(retn != 0)
		{
			p->status = -2;
		}
		else
		{
			p->status = -1;
		}
	}
	send(newsockfd,p,sizeof(*p),0);
}
void doBookList(MSG *p,int newsockfd)
{
	char **result = NULL;
	int row,column;
	char sql[200];
	int i;
	sprintf(sql,"select bookid from book_info;");
	int ret = mySqlite3Gettable(db,sql);
	p->status = ret;
	send(newsockfd,p,sizeof(*p),0);
	sprintf(sql,"select bookid,bookname,bookauthor from book_info;");
	ret = sqlite3_get_table(db,sql,&result,&row,&column,NULL);
	for(i=1;i<=row;i++)
	{
		p->bookid = atoi(result[i*column+0]);
		strcpy(p->bookname,result[i*column+1]);
		strcpy(p->bookauthor,result[(i*column+2)]);
		p->status = 1;
		send(newsockfd,p,sizeof(*p),0);
	}
	p->status = 0;
	send(newsockfd,p,sizeof(*p),0);
}
void doSerch(MSG *p,int newsockfd)
{
	char sql[200] = {0};
	int i;
	if(p->status == 1)
	{
		printf("书名查找!\n");
		sprintf(sql,"select bookname,bookauthor,bookintro from book_info where bookname = '%s';",p->bookname);
	    char **result = NULL;
	    int row,column;
	    int ret = sqlite3_get_table(db,sql,&result,&row,&column,NULL);
		strcpy(p->bookname,result[(ret+1)*column+0]);
		strcpy(p->bookauthor,result[(ret+1)*column+1]);
		strcpy(p->bookintro,result[(ret+1)*column+2]);
		p->status = 1;
		send(newsockfd,p,sizeof(*p),0);
		p->status = 0;
		send(newsockfd,p,sizeof(*p),0);
	}
	else if(p->status == 2)
	{
		printf("作者查找!\n");
		sprintf(sql,"select bookname,bookauthor,bookintro from book_info where bookauthor = '%s';",p->bookauthor);
		char **result = NULL;
		int row,column;
		sqlite3_get_table(db,sql,&result,&row,&column,NULL);
		for(i=1;i<=row;i++)
		{
			strcpy(p->bookname,result[i*column+0]);
			strcpy(p->bookauthor,result[i*column+1]);
			strcpy(p->bookintro,result[i*column+2]);
			p->status = 1;
			send(newsockfd,p,sizeof(*p),0);
		}
		p->status = 0;
		send(newsockfd,p,sizeof(*p),0);
	}
}
void doReadBook(MSG *p, int newsockfd)
{
	int chaid = p->chapterid;
	int boid = p->bookid;
	printf("%d %d\n",chaid,boid);
    char sql[200] = {0};
    char **result = NULL;
    int row, column;
	if(p->status == PROCHAPTER)
	{
		chaid = p->chapterid;
	}
	else if(p->status == NEXTCHAPTER)
	{
		chaid = p->chapterid;
	}
    sprintf(sql, "select title,content from chapter_info where chapterid = %d and bookid = %d;", chaid, boid);
	int ret = mySqlite3Gettable(db,sql);
	printf("%d\n",ret);
    sqlite3_get_table(db, sql, &result, &row, &column, NULL);
    strcpy(p->chaptertitle,result[1*column]);
   	strcpy(p->bookcontent,result[1*column+1]);
    send(newsockfd,p,sizeof(*p),0);
	sprintf(sql,"insert into readhis_info values(%d,'%s',%d,%d,%d);",PublicID++,p->username,p->bookid,p->chapterid,PublicID);
	mySqlite3Exec(db,sql);
	printf("历史记录添加成功!\n");
}
void doPutBook(MSG *p,int newsockfd)
{
	char sql[200] = {0};
	if(p->status == 1)
	{	
		sprintf(sql,"select bookid from book_info;");
		int ret = mySqlite3Gettable(db,sql);
		sprintf(sql,"insert into book_info values(%d,'%s','%s','%s');",ret+1,p->bookname,p->bookauthor,p->bookintro);
        p->status = 3;
	}
	else if(p->status == 2)
	{
		sprintf(sql,"insert into chapter_info values(%d,%d,'%s','%s');",p->chapterid,p->bookid,p->chaptertitle,p->bookcontent);
		p->status = 4;
	}
	mySqlite3Exec(db,sql);
	if(p->status == 3)
	{
		printf("添加成功!\n");	
	}
	else if(p->status == 4)
	{
		printf("更新成功!\n");
	}
	send(newsockfd,p,sizeof(*p),0);
}
void doGetBook(MSG *p,int newsockfd)
{
    char sql[200] = {0};
    char **result = NULL;
    int row, column;
    sprintf(sql, "select title, content from chapter_info where bookid = %d and chapterid = %d;",
    p->bookid, p->chapterid);
    int ret = sqlite3_get_table(db,sql,&result,&row,&column,NULL);
	char full_content[600] = {0};
    sprintf(full_content, "%s \n%s",result[1*column],result[1*column+1]);
    strcpy(p->bookcontent,full_content);
    p->status = 1;
    send(newsockfd,p,sizeof(*p), 0);
    printf("已发送章节 %d 内容，长度：%d\n", p->chapterid, strlen(p->bookcontent));
}
void doReadHis(MSG *p,int newsockfd)
{
    char sql[200] = {0};
    char **result = NULL;
    int row, column;
	int i;
	sprintf(sql,"select bookid,chapterid from readhis_info;");
    sqlite3_get_table(db, sql, &result, &row, &column, NULL);
	for(i=0;i<row;i++)
	{
		p->bookid = atoi(result[i*column+0]);
		p->chapterid = atoi(result[i*column+1]);
		p->status = 1;
		send(newsockfd,p,sizeof(*p),0);
	}
	p->status=0;
	send(newsockfd,p,sizeof(*p),0);
}
void *doSever(void *p)
{
	int newsockfd = *(int*)p;
	MSG s = {0};
	while(1)
	{
		int ret = recv(newsockfd,&s,sizeof(s),0);
		if(ret>0)
		{
			printf("type is %d\n",s.type);
			switch(s.type)
			{
			case REGISTER:
				doRegister(&s,newsockfd);
				break;
			case LOGIN:
				doLogin(&s,newsockfd);
				break;
			case BOOKLIST:
	 			doBookList(&s,newsockfd);
				break;
			case BOOKSEARCH:
				doSerch(&s,newsockfd);
				break;
			case STARTREAD:
			//case PROCHAPTER:
			//case NEXTCHAPTER:
				doReadBook(&s,newsockfd);
				break;
			case PUTBOOK:
				doPutBook(&s,newsockfd);
			case GETBOOK:
				doGetBook(&s,newsockfd);
				break;
			case READHIS:
				doReadHis(&s,newsockfd);
				break;
			}
		}
	}

}
int main(int argc, const char *argv[])
{
	char sql[200] = {0};
	int ret = sqlite3_open("book.db",&db);
	if(ret!=0)
	{
		perror("sqlite3_open");
		exit(-1);
	}
	printf("create database success!\n");
	sprintf(sql,"create table if not exists user_info(username varchar(30),passwd varchar(30));");
	mySqlite3Exec(db,sql);
	sprintf(sql,"create table if not exists book_info(bookid integer,bookname varchar(20),bookauthor varchar(20),bookintro varchar(200));");
	mySqlite3Exec(db,sql);
	sprintf(sql,"create table if not exists chapter_info(chapterid integer,bookid integer,title varchar(20),content varchar(500));");
	mySqlite3Exec(db,sql);
	sprintf(sql,"create table if not exists readhis_info(id integer,username varchar(20),bookid integer,chapterid integer,readpos integer);");
	mySqlite3Exec(db,sql);
	int sockfd,newsockfd;
	sockfd = socket(AF_INET,SOCK_STREAM,0);
	if(sockfd==-1)
	{
		perror("socket");
		exit(-1);
	}
	printf("sockfd is %d\n",sockfd);
	struct sockaddr_in severaddr = {0};
	severaddr.sin_family = AF_INET;
	severaddr.sin_port = htons(6666);
	severaddr.sin_addr.s_addr = htonl(INADDR_ANY);
	ret = bind(sockfd,(struct sockaddr*)&severaddr,sizeof(severaddr));
	if(ret==-1)
	{
		perror("bind");
		exit(-1);
	}
	listen(sockfd,5);
	struct sockaddr_in clientaddr = {0};
	int len = sizeof(clientaddr);
	pthread_t id;
	while(1)
	{
		newsockfd = accept(sockfd,(struct sockaddr*)&clientaddr,&len);
		printf("%d对应客户%s---%d建立连接!\n",newsockfd,inet_ntoa(clientaddr.sin_addr),ntohs(clientaddr.sin_port));
		pthread_create(&id,NULL,doSever,&newsockfd);
	}
	close(sockfd);
	return 0;
}

