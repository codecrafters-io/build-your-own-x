#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
//####################Structures#################################
// ****INPUT*********
typedef struct
{
  char *buffer;
  size_t buffer_length; // un signed
  ssize_t input_length;
} InputBuffer;

//********Row in the table***************
#define coloumn_username_size 32
#define column_email_size 255
typedef struct
{
  uint32_t id;
  char username[coloumn_username_size+1];
  char email[column_email_size+1];
} Row;

//*********execution representation**********
typedef enum
{
  EXECUTE_SUCCESS,
  EXECUTE_TABLE_FULL
} ExecuteResult;

//********stuctute of enum type to represent "." cmds success and failure*******
typedef enum
{
  META_COMMAND_SUCCESS,
  META_COMMAND_UNRECOGNIZED_COMMAND
} MetaCommandresult;
//*********structure of enum type to represent query success and failure**********
typedef enum
{
  PREPARE_SUCCESS,
  PREPARE_UNRECOGNIZED_STATEMENT,
  PREPARE_SYNTAX_ERROR,
  PREPARE_STRING_TOO_LONG,
  PREPARE_NEGATIVE_ID

} PreparedResult;
//***********structure of enum type to represent the query types***********
typedef enum
{
  STATEMENT_INSERT,
  STATEMENT_SELECT
} StatementType;

//**********structure of enum type to represent the query type*************
typedef struct
{
  StatementType type;
  Row row_to_insert;
} Statement;
//********structure of Table**********
typedef struct
{
  uint32_t num_rows;
  //void *pages[table_max_pages];
  Pager* pager;
} Table;

//***************Pager is a Abstraction for Memory*****************
typedef struct
{
int file_discription;
uint32_t file_length;
void *pages[table_max_pages];
}Pager;
//############################END########################################

//------fuction to return size of attributes of struct type----------
#define size_Of_Attribute(Struct, Attribute) sizeof(((Struct *)0)->Attribute)
//*************sizes of attributes*******************
const uint32_t size_of_id = size_Of_Attribute(Row, id);
const uint32_t size_of_username = size_Of_Attribute(Row, username);
const uint32_t size_of_email = size_Of_Attribute(Row, email);
const uint32_t offset_id = 0;
const uint32_t offset_username = offset_id + size_of_id;
const uint32_t offset_email = offset_username + size_of_username;
const uint32_t Row_size = size_of_id + size_of_username + size_of_email;
//#####################################################
//-------serialization and deserialization----------
void seriliaze_row(Row *source, void *dest)
{
  memcpy(dest + offset_id, &(source->id), size_of_id);
  memcpy(dest + offset_username, &(source->username), size_of_username);
  memcpy(dest + offset_email, &(source->email), size_of_email);
}

void deserialize_row(void *source, Row *dest)
{
  memcpy(&(dest->id), source + offset_id, size_of_id);
  memcpy(&(dest->username), source + offset_username, size_of_username);
  memcpy(&(dest->email), source + offset_email, size_of_email);
}
//###################################################
//--------freeing memory------------
void close_input_buffer(InputBuffer *input_buffer)
{
  free(input_buffer->buffer);
  free(input_buffer);
}
//--------------------------------------
//*************Table consists of multiple pages init multiple rows*****************
const uint32_t page_size = 4096;
#define table_max_pages 100
const uint32_t Rows_per_page = page_size / Row_size;
const uint32_t TABLE_MAX_ROWS = Rows_per_page * table_max_pages;
//*************************************
//
void* get_page(Pager* pager,uint32_t page_num){
  if(page_num>table_max_pages){
     printf("Tried to fetch page number out of bounds. %d > %d\n", page_num, TABLE_MAX_PAGES);
     exit();
  }
  if(pager->pages[page_num] == NULL){
    void* pager = malloc(sizeof(page_size));
    uint32_t num_pages = pager->file_length / page_size;
    if(pager->file_length % page_size){
      num_pages += 1;
    }
    
    
  }
}
//
//--------returns slot for Row in memory-------------
void* row_slot(Table *table, uint32_t row_num)
{
  uint32_t page_num = row_num / Rows_per_page;
  void *page = get_page(table->pager, page_num);
  uint32_t row_offset = row_num % Rows_per_page;
  uint32_t byte_offset = row_offset * Row_size;
  return page + byte_offset;
}
//--------------------------------------------------
//----------function to identify meta commands-----------------
MetaCommandresult do_Meta_Command(InputBuffer *input)
{
  if (strcmp(".exit", input->buffer) == 0)
  {
    close_input_buffer(input);
    exit(0);
  }
  else
  {
    return META_COMMAND_UNRECOGNIZED_COMMAND;
  }
}
//---------------------------------------------------------------
//------------------printing row---------------------------------
void print_row(Row *row)
{
  printf("(%d, %s, %s)\n", row->id, row->username, row->email);
}
//---------------------------------------------------------------

//----------Inserting Row Into The Table-------------------------
PreparedResult prepare_insert(Statement* statement,InputBuffer* input){
  statement->type = STATEMENT_INSERT;
  char* keyword = strtok(input->buffer," ");
    char* String_id = strtok(NULL," ");
    char* user_name = strtok(NULL," ");
    char* email = strtok(NULL," ");
     if(keyword==NULL||String_id==NULL||user_name==NULL||email==NULL){
      return PREPARE_SYNTAX_ERROR;
     }
     int id = atoi(String_id);
     if(id<0){
      return PREPARE_NEGATIVE_ID;
     }
     if(strlen(user_name)>coloumn_username_size||strlen(email)>column_email_size){
      return PREPARE_STRING_TOO_LONG;
     }
     statement->row_to_insert.id = id;
     strcpy(statement->row_to_insert.username,user_name);
     strcpy(statement->row_to_insert.email,email);
     return PREPARE_SUCCESS;
}
//----------------------------------------------------------------------
//-----------function to set statement type and return success or unknoum cmd-------
PreparedResult prepare_Statement(Statement *statement, InputBuffer *input)
{
  if (strncmp("insert", input->buffer, 6) == 0)
  { 
    prepare_insert(statement,input);
  }
  else if (strncmp("select", input->buffer, 6) == 0)
  {
    statement->type = STATEMENT_SELECT;
    return PREPARE_SUCCESS;
  }
  else
  {
    return PREPARE_UNRECOGNIZED_STATEMENT;
  }
}
//----------------------------------------------------------------------------------

//-------function which returns input_buffer with default values set like null,0,0.------
InputBuffer *new_input_buffer()
{
  InputBuffer *input_buffer = malloc(sizeof(InputBuffer));
  input_buffer->buffer = NULL;
  input_buffer->buffer_length = 0;
  input_buffer->input_length = 0;

  return input_buffer;
}
//------------------------------------------------------------------------------------------
//$$$$$$$$$$$$$$$$$$$$
//-------Executing the INSERT statement using serize...-------------------------------------
ExecuteResult execute_insert(Statement *statement, Table *table)
{
  if (table->num_rows >= table_max_pages)
  {
    return EXECUTE_TABLE_FULL;
  }
  Row *row_to_insert = &(statement->row_to_insert);
  seriliaze_row(row_to_insert, row_slot(table, table->num_rows));
  table->num_rows += 1;
  return EXECUTE_SUCCESS;
}
//-------Executing the SELECT statement using serize...-------------------------------------
ExecuteResult execute_select(Statement *statement, Table *table)
{
  Row row;
  for (uint32_t i = 0; i < table->num_rows; i++)
  {
    deserialize_row(row_slot(table, i), &row);
    print_row(&row);
  }
  return EXECUTE_SUCCESS;
}
//----------fuction to execute cmds-----------------------------------------------------------
ExecuteResult execute_statement(Statement *statement, Table *table)
{
  switch (statement->type)
  {
  case STATEMENT_INSERT:
    return execute_insert(statement, table);
  case STATEMENT_SELECT:
    return execute_select(statement, table);
  }
}
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$

//---------function to print console---------------
void print_prompt() { printf("db > "); }
//-------------------------------------------------

//---------function to take input------------------
void read_input(InputBuffer *input_buffer)
{
  ssize_t bytes_read =
      getline(&(input_buffer->buffer), &(input_buffer->buffer_length), stdin);

  if (bytes_read <= 0)
  {
    printf("Error reading input\n");
    exit(EXIT_FAILURE);
  }

  // Ignore trailing newline
  input_buffer->input_length = bytes_read - 1;
  input_buffer->buffer[bytes_read - 1] = 0;
}
//---------------------------------------------------

//----------------function to open/create file------------
Pager* pager_open(const char* filename){
  int fd = open(filename, O_RDWR | O_CREATE, S_IRUSR | S_IWUSR);
  if(fd==-1){
    printf("Unable to open file\n");
    exit();
    off_t file_length = lseek(fd, 0, SEEK_END);
    Pager* pager = malloc(sizeof(Pager));                                          
    pager->file_discription  = fd;
    pager->file_length = file_length;
    for (uint32_t i = 0; i < table_max_pages; i++) {
    pager->pages[i] = NULL;
  }
    return pager;
  }
}
//-----------------------------------------------------------

//--------function to create new TABLE----------------
Table *db_open(const char* filename)
{
  Pager *pager = pager_open(const char* filename);                       
  uint32_t num_rows = pager->file_length / Row_size;
  Table* table = malloc(sizeof(Table);
  table->pager = pager;
  table->num_rows = num_rows;
  return table;
}
//----------function to Free a TABLE-------------------
void free_table(Table *table)
{
  for (int i = 0; table->pages[i]; i++)
  {
    free(table->pages[i]);
  }
  free(table);
}
//-------------------------------------------------------

//*************************main function with while loop*****************************************
int main(int argc, char *argv[])
{
  InputBuffer *input_buffer = new_input_buffer();
  Table *table = new_table();
  while (true)
  {
    print_prompt();           // db >
    read_input(input_buffer); // reading input

    if (input_buffer->buffer[0] == '.')
    {
      switch (do_Meta_Command(input_buffer))
      {
      case (META_COMMAND_SUCCESS):
        continue;
      case (META_COMMAND_UNRECOGNIZED_COMMAND):
        printf("Unrecognized command '%s'\n", input_buffer->buffer);
        continue;
      }
    }

    Statement statement;
    switch (prepare_Statement(&statement, input_buffer))
    {
    case PREPARE_SUCCESS:
      break;
    case PREPARE_SYNTAX_ERROR:
      printf("Syntax error. Could not parse statement.\n");
      continue;
    case PREPARE_STRING_TOO_LONG:
       printf("String is too long.\n");
       continue;
    case PREPARE_UNRECOGNIZED_STATEMENT:
      printf("Unrecognized command.. %s\n", input_buffer->buffer);
      continue;
    case PREPARE_NEGATIVE_ID:
      printf("ID must be positive.\n");
      continue;
    }
    switch (execute_statement(&statement, table))
    {
    case (EXECUTE_SUCCESS):
      printf("Executed.\n");
      break;
    case (EXECUTE_TABLE_FULL):
      printf("Error: Table full.\n");
      break;
    }
  }
}
