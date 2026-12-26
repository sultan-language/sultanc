/* Names of types that are no records. */
enum color { RED, GREEN = 5 };
enum color next_color(enum color c);
typedef enum shade { DARK, LIGHT } shade;
enum lamp { LAMP_OFF, LAMP_ON };
int lamp(void);
typedef void handle;
handle *open_handle(int *value);
typedef double matrix[2][3];
double corner(matrix m);
