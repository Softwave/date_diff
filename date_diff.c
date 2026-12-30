/*
 * date_diff.c
 *
 * by Softwave
 * https://s0ftwave.net/
 *
 * A tiny motif program to find the
 * difference between two dates in days.
 * Requites Motif libs.
 * cc -std=c99 -Wall -Wextra -o date_diff date_diff.c -lXm -lXt -lX11
 *
 * CC0/Public Domain
 */

#include <X11/Intrinsic.h>
#include <Xm/XmStrDefs.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <locale.h>

#include <Xm/Xm.h>
#include <Xm/Label.h>
#include <Xm/PushB.h>
#include <Xm/RowColumn.h>
#include <Xm/TextF.h>
#include <Xm/Form.h>

void set_widget_base_colour(Widget w, const char *color_spec)
{
    Display *dpy = XtDisplay(w);
    Colormap cmap = DefaultColormapOfScreen(XtScreen(w));
    XColor exact, screen_color;

    // Colour spec can be a hex string or an rgb.txt name.
    if (XAllocNamedColor(dpy, cmap, color_spec, &screen_color, &exact))
    {
        XmChangeColor(w, screen_color.pixel);
    }
}

void set_widget_text_colour(Widget w, const char *color_spec)
{
    Display *dpy = XtDisplay(w);
    Colormap cmap = DefaultColormapOfScreen(XtScreen(w));
    XColor exact, screen_color;

    if (XAllocNamedColor(dpy, cmap, color_spec, &screen_color, &exact))
    {
        XtVaSetValues(w, XmNforeground, screen_color.pixel, NULL);
    }
}

typedef struct
{
    Widget start;
    Widget end;
    Widget result;
} App;

static int is_leap(int year)
{
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

// Parse YYYY-MM-DD & convert it to a Gregorian day num
static int parse_date(const char *s, long *days)
{
    static const int month_days[] = {31, 28, 31, 30, 31, 30,
                                     31, 31, 30, 31, 30, 31};
    int year, month, day, max_day;
    long y, total;

    if (strlen(s) != 10 || s[4] != '-' || s[7] != '-')
        return 0;

    for (int i = 0; i < 10; i++)
    {
        if (i != 4 && i != 7 && (s[i] < '0' || s[i] > '9'))
            return 0;
    }

    year = (s[0] - '0') * 1000 + (s[1] - '0') * 100 + (s[2] - '0') * 10 +
           (s[3] - '0');
    month = (s[5] - '0') * 10 + (s[6] - '0');
    day = (s[8] - '0') * 10 + (s[9] - '0');

    if (year < 1 || month < 1 || month > 12)
        return 0;

    max_day = month_days[month - 1] + (month == 2 && is_leap(year));
    if (day < 1 || day > max_day)
        return 0;

    y = year - 1;
    total = 365 * y + y / 4 - y / 100 + y / 400;
    for (int i = 1; i < month; i++)
        total += month_days[i - 1] + (i == 2 && is_leap(year));

    *days = total + day;
    return 1;
}

static void fill_today(Widget widget, XtPointer client_data,
                       XtPointer call_data)
{
    Widget field = (Widget)client_data;
    time_t now = time(NULL);
    struct tm *tm_info;
    char date[32];

    (void)widget;
    (void)call_data;

    if (now == (time_t)-1 || (tm_info = localtime(&now)) == NULL ||
        strftime(date, sizeof date, "%Y-%m-%d", tm_info) == 0)
    {
        fprintf(stderr, "Could not determine the current date.\n");
        return;
    }

    XmTextFieldSetString(field, date);
}

static void calculate(Widget widget, XtPointer client_data, XtPointer call_data)
{
    App *app = (App *)client_data;
    char *start = XmTextFieldGetString(app->start);
    char *end = XmTextFieldGetString(app->end);
    char message[128];
    long a, b;
    XmString label;

    (void)widget;
    (void)call_data;

    if (!parse_date(start, &a) || !parse_date(end, &b))
    {
        snprintf(message, sizeof message, "Enter valid dates as YYYY-MM-DD.");
    }
    else
    {
        long difference = a > b ? a - b : b - a;
        // We are formatting for comma'd nums if big enough
        // And days is day if it's just 1. Otherwise it's days.
        snprintf(message, sizeof message, "Difference: %'zu day%s", difference,
                 difference == 1 ? "" : "s");
    }

    XtFree(start);
    XtFree(end);

    label = XmStringCreateLocalized(message);
    XtVaSetValues(app->result, XmNlabelString, label, NULL);
    XmStringFree(label);
}

void copy_widget_height(Widget source_widget, Widget target_widget)
{
    Dimension height;

    /* 1. Retrieve the height (must pass a pointer to Dimension) */
    XtVaGetValues(source_widget, XmNheight, &height, NULL);

    /* 2. Apply the height to another widget (pass Dimension by value) */
    XtVaSetValues(target_widget, XmNheight, height, NULL);
}

static Widget create_date_row(Widget parent, const char *name)
{
    Widget row = XtVaCreateManagedWidget(name, xmFormWidgetClass, parent, NULL);
    set_widget_base_colour(row, "#afb3c3");

    Widget today = XtVaCreateManagedWidget(
        " T ", xmPushButtonWidgetClass, row, XmNleftAttachment, XmATTACH_FORM,
        XmNtopAttachment, XmATTACH_FORM, XmNmarginHeight, 12, NULL);
    // XmNmarginWidth, 8, XmNmarginHeight, 8, NULL);
    Widget field = XtVaCreateManagedWidget(
        "date", xmTextFieldWidgetClass, row, XmNcolumns, 16, XmNleftAttachment,
        XmATTACH_WIDGET, XmNleftWidget, today, XmNleftOffset, 5,
        XmNrightAttachment, XmATTACH_FORM, XmNtopAttachment, XmATTACH_FORM,
        NULL);

    copy_widget_height(field,
                       today); // Match button height to text field height

    XtVaSetValues(today, XmNbottomAttachment, XmATTACH_OPPOSITE_WIDGET,
                  XmNbottomWidget, field, NULL);

    // A kinda ivory-type colour
    // like old paper
    set_widget_base_colour(field, "#fff8e7");
    XtAddCallback(today, XmNactivateCallback, fill_today, field);
    return field;
}

int main(int argc, char **argv)
{
    setlocale(LC_NUMERIC, "");
    XtAppContext context;
    Widget window, layout, button;
    App app;

    window = XtVaAppInitialize(&context, "DateDifference", NULL, 0, &argc, argv,
                               NULL, XmNtitle, "date_diff", XmNwidth, 220,
                               XmNheight, 170, NULL);

    layout =
        XtVaCreateManagedWidget("layout", xmRowColumnWidgetClass, window,
                                XmNmarginWidth, 8, XmNmarginHeight, 8, NULL);

    set_widget_base_colour(layout, "#afb3c3"); // Grey

    Widget s_d = XtVaCreateManagedWidget(
        "Start date (YYYY-MM-DD):", xmLabelWidgetClass, layout, NULL);
    set_widget_base_colour(s_d, "#afb3c3"); // Grey

    app.start = create_date_row(layout, "startRow");
    Widget e_d = XtVaCreateManagedWidget(
        "End date (YYYY-MM-DD):", xmLabelWidgetClass, layout, NULL);
    set_widget_base_colour(e_d, "#afb3c3"); // Grey
    app.end = create_date_row(layout, "endRow");

    // Green button with white text.
    button = XtVaCreateManagedWidget(
        "Calculate", xmPushButtonWidgetClass, layout, XtVaTypedArg,
        XmNbackground, XmRString, "#568b83", sizeof("#568b83"), XtVaTypedArg,
        XmNforeground, XmRString, "#ffffff", sizeof("#ffffff"), XtVaTypedArg,
        XmNarmColor, XmRString, "#3d6c65", sizeof("#3d6c65"),
        XmNshadowThickness, 3, NULL);

    // Results text is dark teal #285c55
    app.result = XtVaCreateManagedWidget("Enter two dates.", xmLabelWidgetClass,
                                         layout, NULL);
    set_widget_base_colour(app.result, "#afb3c3"); // Grey
    set_widget_text_colour(app.result, "#285c55");

    XtAddCallback(button, XmNactivateCallback, calculate, &app);
    // Add callbacks for pressing enter in the text fields
    XtAddCallback(app.start, XmNactivateCallback, calculate, &app);
    XtAddCallback(app.end, XmNactivateCallback, calculate, &app);

    XtRealizeWidget(window);
    XtAppMainLoop(context);
    return 0;
}
