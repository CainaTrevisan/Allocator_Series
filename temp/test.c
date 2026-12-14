#define STRING_IMPLEMENTATION
#include "string.h"

#define DYNAMIC_ARRAY_IMPLEMENTATION
#include "dynamic_array.h"

typedef enum {
  TOK_IDENT  = 256,
  TOK_NUMBER = 257
} Token_Kind;

const char * token_kind_names[] = {
  [TOK_IDENT]  = "TOK_IDENT",
  [TOK_NUMBER] = "TOK_NUMBER",
};

typedef struct {
  Token_Kind  kind;
  String_View string;
  int64_t    number;
} Token;

typedef struct {
  Token * data;
  size_t len;
  size_t cap;
} Tokens;

int64_t sv_to_int(String_View sv) {
  int64_t res = sv.data[sv.len - 1] - '0';
  int64_t unit = 10; 
  
  for (size_t i = 1; i < sv.len; i += 1) {
    int64_t c = sv.data[sv.len - i - 1] - '0';
    res += c * unit;
    unit *= 10;
}  
  
  return res;
}

Token parse_ident(String_View input[static 1]) {
  size_t end = 1;
  char c = input->data[end];
  
  while(isalnum(c) && end <= input->len) {
    end += 1;
    c = input->data[end];
  }
  
  Token t =  {
    .kind = TOK_IDENT,
    .string = sv_slice(*input, 0, end),
  };

  *input = sv_slice(*input, end, input->len);
  
  return t;
}

Token parse_number(String_View input[static 1]) {
  size_t end = 1;
  char c = input->data[end];
  
  while(isalnum(c) && end <= input->len) {
    end += 1;
    c = input->data[end];
  }
  
  Token t =  {
    .kind = TOK_NUMBER,
    .string = sv_slice(*input, 0, end),
  };
  t.number = sv_to_int(t.string);

  *input = sv_slice(*input, end, input->len);
  
  return t;
}

Token parse_char(String_View input[static 1]) {
  Token t = { 
    .kind = input->data[0],
    .string = sv_slice(*input, 0, 1),
  };

  *input = sv_slice(*input, 1, input->len);
  
  return t;
}

Tokens tokenize(String_View input) {
  Tokens tokens = {0};
  
  while (input.len > 0) {
    char c = input.data[0];
    Token t = {0};

    if (isspace(c)) {
      input = sv_slice(input, 1, input.len);
      continue;
    }
    
    if (isalpha(c)) {
      t = parse_ident(&input);
      
    } else if(isdigit(c)) {
      t = parse_number(&input);
    
    } else {
      t = parse_char(&input);
    }

    // sv_print(t.string);
    da_append(&tokens, t);
  }
  
  return tokens;
}

void token_print(Token t) {
  printf("Token{");
  if (t.kind > 255) {
    printf("%s", token_kind_names[t.kind]);
  } else {
    printf("\'%c\'", t.kind);
  }
  printf(", ");
  sv_print(t.string);
  printf(", ");
  printf("%ld", t.number);
  printf("}\n");
}

typedef struct Node {
  Token token;
  size_t left;
  size_t right;
} Node;

void expect_number(Token t) {
  if (t.kind != TOK_NUMBER) {
    fprintf(stderr, "Expected a Number to begin expression. Got: ");
    sv_print(t.string);
    exit(1);
  }
}

bool token_is_binop(Token t) {
  const char binops[] = {'+', '-', '*', '/'};

  for (size_t i = 0; i < ARRAY_SIZE(binops); i += 1) {  
    if (t.kind == binops[i]) {
      return true;
    }
  }
  return false;
}

void expect_binop(Token t) {
  if (!token_is_binop(t)) {
    fprintf(stderr, "Expected a binary operation. Like '+' or '*'. Got: ");
    sv_print(t.string);
    exit(1);
  }
}

typedef struct {
  Node * data;
  size_t len;
  size_t cap;
} Nodes;

typedef struct { 
  Nodes nodes;
  size_t root;
} Ast;

#if 0
Nodes parse(Tokens tokens) {

  Nodes ast = {0};

  Token token_left = tokens.data[0];
  expect_number(token_left);
  Node left = { .token = token_left };
  da_append(&ast, (Node){0});
  da_append(&ast, left);
  
  for (size_t i = 1; i < tokens.len - 1; i += 2) {
    Token token_parent = tokens.data[i];
    Token token_right  = tokens.data[i + 1];
    expect_binop(token_parent);
    expect_number(token_right);

    Node right = { .token = token_right };
    da_append(&ast, right);
    
    Node * parent = &ast.data[i - 1];
    *parent = (Node) {
      .token = token_parent,
      .left  = i,
      .right = i + 1,
    };
    
  }
    
  return ast;
}
#endif

bool op_stack_has_equal_or_higher_precedence(Tokens stack, Token t) {
  
  if (!stack.len) {
    return false;
  }
  
  int precedence[] = {
    ['+'] = 1,
    ['-'] = 1,
    ['*'] = 2,
    ['/'] = 2,
  };
  
  Token top = stack.data[stack.len - 1];
  return precedence[top.kind] >= precedence[t.kind];
}

Token token_pop(Tokens tokens[static 1]) {
  Token res = {0};
  
  if (tokens->len > 0) {
    tokens->len -= 1;
    res = tokens->data[tokens->len];
    tokens->data[tokens->len] = (Token){0};
    return res;
  }
  
  return res;
}

bool token_is_left_paren(Token t) {
  return t.kind == '(';
}

bool token_is_right_paren(Token t) {
  return t.kind == ')';
}

Tokens polish(Tokens tokens) {
  
  Tokens res = { .cap = tokens.len };
  Tokens op_stack = {.cap = tokens.len };
  
  for (size_t i = 0; i < tokens.len; i += 1) {
    Token t = tokens.data[tokens.len - i - 1];
    
    if (t.kind == TOK_NUMBER) {
      da_append(&res, t);
      
    } else if (token_is_binop(t)) {
      if (op_stack_has_equal_or_higher_precedence(op_stack, t)) {
        Token top = token_pop(&op_stack);
        da_append(&res, top);
      }
      da_append(&op_stack, t);
      
    } else if (token_is_right_paren(t)) {
      da_append(&op_stack, t);
      
    } else if (token_is_left_paren(t)) {
      Token top = token_pop(&op_stack);
      while (!token_is_right_paren(top)) {
        da_append(&res, top);
        top = token_pop(&op_stack);
      }
    }
  }

  while (op_stack.len > 0) {
    Token top = token_pop(&op_stack);
    da_append(&res, top);
  }

  return res;
}

int64_t add(int64_t a, int64_t b) {
  return a + b;
}

int64_t sub(int64_t a, int64_t b) {
  return a - b;
}

int64_t mul(int64_t a, int64_t b) {
  return a * b;
}

int64_t divide(int64_t a, int64_t b) {
  return a / b;
}

int64_t eval_binop(Token t, Token left, Token right) {
  int64_t (*binop[])(int64_t, int64_t) = {
    ['+'] = add,
    ['-'] = sub,
    ['*'] = mul,
    ['/'] = divide,
  };

  return binop[t.kind](left.number, right.number);
}

int64_t interpret(Tokens expr) {

  int64_t result = 0;
  
  Tokens number_stack = {0};
  
  for (size_t i = 0; i < expr.len; i += 1) {
    Token t = expr.data[i];
    if (t.kind == TOK_NUMBER) {
      da_append(&number_stack, t);
    } else if (token_is_binop(t)) {
      Token left = token_pop(&number_stack);
      Token right = token_pop(&number_stack);
      result = eval_binop(t, left, right);
      Token res = {
        .kind = TOK_NUMBER,
        .number = result
      };
      da_append(&number_stack, res);
    }
  }
  putchar('\n');
  return result;
}

const char input[] = 
"2 + 2 * (3 - 3 * (0 - 4 * 2)) + (20 - 8 / 2 ) - 1\n";

int main(void) {

  Tokens tokens = tokenize(sv(input));

  for(size_t i = 0; i < tokens.len; i += 1) {
    Token t = tokens.data[i];
    token_print(t);
  }
  putchar('\n');

  Tokens expr = polish(tokens);
  for(size_t i = 0; i < expr.len; i += 1) {
    Token t = expr.data[i];
    token_print(t);
  }

  int64_t result = interpret(expr);
  printf("%ld\n", result);
   
  return 0;
}

/*
TODO:
[ ] Unary operations
[ ] comparisons
[ ] bitwise operations
[ ] logical operations
[ ] variables

*/
