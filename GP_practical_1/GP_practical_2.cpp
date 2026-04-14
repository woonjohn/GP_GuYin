//#include <Windows.h>
//#include <gl/GL.h>
//#include <math.h>
//
//#pragma comment (lib, "OpenGL32.lib")
//
//#define WINDOW_TITLE "OpenGL Window"
//
////global system values
//int questionNum = 1;
//float positionX = 0.0f;
//float positionY = 0.0f;
//float movementSpeed = 0.01;
//float rotationAngle = 0.0f;
//int effectOn = 0;
//float colorRed, colorGreen, colorBlue = 0.0f;
//float orbitAngle = 0.0f;
//float boxSize = 0.05f;
//int boxGrowth = 1;
//
//float cloudPositionX = 0.0f;
//
//LRESULT WINAPI WindowProcedure(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
//{
//	switch (msg)
//	{
//	case WM_DESTROY:
//		PostQuitMessage(0);
//		break;
//
//	case WM_KEYDOWN:
//		switch (wParam)
//		{
//		case VK_ESCAPE:
//			PostQuitMessage(0);
//			break;
//		case 0x31://press 1
//			questionNum = 1;
//			orbitAngle = 0.0f;
//			break;
//		case 0x32://press 2
//			questionNum = 2;
//			orbitAngle = 0.0f;
//			break;
//		case 0x33://press 3
//			questionNum = 3;
//			orbitAngle = 0.0f;
//			break;
//		case 0x34://press 4
//			questionNum = 4;
//			orbitAngle = 0.0f;
//
//			//Reset expendable box
//			boxSize = 0.05f;
//			boxGrowth = 1;
//			break;
//		case 0x35://press 5
//			questionNum = 5;
//			orbitAngle = 0.0f;
//			break;
//		case 0x36://press 6
//			questionNum = 6;
//			orbitAngle = 0.0f;
//			break;
//		case 0x37://press 7
//			questionNum = 7;
//			orbitAngle = 0.0f;
//			break;
//		case VK_LEFT:
//			positionX -= movementSpeed;
//			cloudPositionX -= movementSpeed;
//			break;
//		case VK_RIGHT:
//			positionX += movementSpeed;
//			break;
//		case VK_UP:
//			positionY += movementSpeed;
//			break;
//		case VK_DOWN:
//			positionY -= movementSpeed;
//			break;
//		case 'R':
//			colorRed = 1.0;
//			colorGreen = 0.0;
//			colorBlue = 0.0;
//			break;
//		case 'G':
//			colorRed = 0.0;
//			colorGreen = 1.0;
//			colorBlue = 0.0;
//			break;
//		case 'B':
//			colorRed = 0.0;
//			colorGreen = 0.0;
//			colorBlue = 1.0;
//			break;
//		case VK_SPACE:
//			positionX = 0.0;
//			positionY = 0.0;
//			colorRed = 1.0;
//			colorGreen = 1.0;
//			colorBlue = 1.0;
//			break;
//		case 'S':
//			effectOn = !effectOn; // If it's 0, it becomes 1. If 1, it becomes 0.
//			break;
//		case 'O':
//			rotationAngle += 1;
//			break;
//		case 'P':
//			rotationAngle -= 1;
//			break;
//		}
//	}
//
//	return DefWindowProc(hWnd, msg, wParam, lParam);
//}
////--------------------------------------------------------------------
//
//bool initPixelFormat(HDC hdc) // Handle to display context, display context is a piece of memory that store what you want to show on screen
//{
//	PIXELFORMATDESCRIPTOR pfd;
//	ZeroMemory(&pfd, sizeof(PIXELFORMATDESCRIPTOR));
//
//	pfd.cAlphaBits = 8;
//	pfd.cColorBits = 32;
//	pfd.cDepthBits = 24;
//	pfd.cStencilBits = 0;
//
//	pfd.dwFlags = PFD_DOUBLEBUFFER | PFD_SUPPORT_OPENGL | PFD_DRAW_TO_WINDOW;
//
//	pfd.iLayerType = PFD_MAIN_PLANE;
//	pfd.iPixelType = PFD_TYPE_RGBA;
//	pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
//	pfd.nVersion = 1;
//
//	// choose pixel format returns the number most similar pixel format available
//	int n = ChoosePixelFormat(hdc, &pfd);
//
//	// set pixel format returns whether it sucessfully set the pixel format
//	if (SetPixelFormat(hdc, n, &pfd))
//	{
//		return true;
//	}
//	else
//	{
//		return false;
//	}
//}
////--------------------------------------------------------------------
//
//float DegreeToRadian(float degree)
//{
//	return degree * 3.142 / 180;
//}
//
//void DrawCircle(float radius)
//{
//	for (int i = 0; i < 360; i += 10)
//	{
//		float tempX = sin(DegreeToRadian(i)) * radius;
//		float tempY = cos(DegreeToRadian(i)) * radius;
//		glVertex2f(tempX, tempY);
//	}
//}
//
//void DrawMovedCircle(float radius, float centerX, float centerY)
//{
//	for (int i = 0; i < 360; i += 10)
//	{
//		float tempX = centerX + sin(DegreeToRadian(i)) * radius;
//		float tempY = centerY + cos(DegreeToRadian(i)) * radius;
//		glVertex2f(tempX, tempY);
//	}
//}
//
//void drawCurvedLine(float centerX, float centerY, float radius, float startAngle, float endAngle) {
//	for (float i = startAngle; i <= endAngle; i += 0.5f) {
//		// Calculate the position of each point on the curve
//		float x = centerX + (cos(DegreeToRadian(i)) * radius);
//		float y = centerY + (sin(DegreeToRadian(i)) * radius);
//
//		glVertex2f(x, y);
//	}
//	glEnd();
//}
//
//void DrawClouds()
//{
//	glPushMatrix();
//	glColor3f(1.0f, 1.0f, 1.0f);
//	glBegin(GL_POLYGON); //draw circle 1
//	DrawCircle(0.1);
//	glEnd();
//		//Right clouds, circle 2,3
//		glPushMatrix();
//			glTranslatef(0.08, -0.02, 0.0);
//			glBegin(GL_POLYGON); //draw circle 2
//			DrawCircle(0.08);
//			glEnd();
//		glPopMatrix();
//
//		glPushMatrix();
//		glScalef(1.4, 1.0, 1.0);
//		glTranslatef(0.09, -0.04, 0.0);
//		glColor3f(1.0f, 1.0f, 1.0f);
//		glBegin(GL_POLYGON); //draw circle 3
//		DrawCircle(0.05);
//		glEnd();
//		glPopMatrix();
//
//		//Left clouds, circle4, 5
//		glPushMatrix();
//		glTranslatef(-0.08, -0.02, 0.0);
//		glBegin(GL_POLYGON); //draw circle 4
//		DrawCircle(0.08);
//		glEnd();
//		glPopMatrix();
//
//		glPushMatrix();
//		glScalef(1.4, 1.0, 1.0);
//		glTranslatef(-0.09, -0.04, 0.0);
//		glColor3f(1.0f, 1.0f, 1.0f);
//		glBegin(GL_POLYGON); //draw circle 5
//		DrawCircle(0.05);
//		glEnd();
//		glPopMatrix();
//	
//	glPopMatrix();
//}
//
//void display()
//{
//	//--------------------------------
//	//	OpenGL drawing
//	//--------------------------------
//
//	glLoadIdentity();
//	glClear(GL_COLOR_BUFFER_BIT);
//	glClearColor(0.3f, 0.3f, 0.3f, 0.0f);
//
//	if (effectOn == 1) {
//		float speed = 0.005f; // Colour changing speed
//
//		if (colorRed >= 1.0f && colorBlue <= 0.0f && colorGreen < 1.0f)
//			colorGreen += speed; // Red to Yellow
//		else if (colorRed > 0.0f && colorGreen >= 1.0f)
//			colorRed -= speed; // Yellow to Green
//		else if (colorGreen >= 1.0f && colorRed <= 0.0f && colorBlue < 1.0f)
//			colorBlue += speed;  // Green to Cyan
//		else if (colorGreen > 0.0f && colorBlue >= 1.0f)
//			colorGreen -= speed; // Cyan to Blue
//		else if (colorBlue >= 1.0f && colorGreen <= 0.0f && colorRed < 1.0f)
//			colorRed += speed;   // Blue to Magenta
//		else if (colorBlue > 0.0f && colorRed >= 1.0f)
//			colorBlue -= speed;  // Magenta to Red
//		else {
//			// Emergency reset if colors get lost (starts at Red)
//			colorRed = 1.0f; colorGreen = 0.0f; colorBlue = 0.0f;
//		}
//	}
//
//	switch (questionNum)
//	{
//	case 1: //Question1
//		glLoadIdentity();
//		glRotatef(rotationAngle, 0.0f, 0.0f, 1.0f);
//		glTranslatef(positionX, positionY, 0.0f);
//
//		glBegin(GL_QUADS);
//		glColor3f(colorRed, colorGreen, colorBlue);
//		glVertex2f(-0.8f, 0.5f);
//		glVertex2f(-0.8f, -0.5f);
//		glVertex2f(0.8f, -0.5f);
//		glVertex2f(0.8f, 0.5f);
//		glEnd();
//
//		break;
//
//	case 2: //Question2 colour-changing star
//		glBegin(GL_TRIANGLE_FAN);
//		if (effectOn == 1) glColor3f(1.0f, 1.0f, 1.0f); // White center for "Glow"
//		else glColor3f(colorRed, colorGreen, colorBlue);
//		glVertex2f(0.0f, 0.0f); // Center of star (hub of fan)
//
//		// 10 points for 5 outer tips, 5 inner notches
//		for (int i = 0; i <= 10; i++) {
//			float angle = DegreeToRadian((i * 36.0f) + 90.0f ); //360 degree / 10 points = 36
//			float radius;
//
//			if (i % 2 == 0) {
//				radius = 0.5f; // Outer tip
//				glColor3f(colorRed, colorGreen, colorBlue);
//			}
//			else {
//				radius = 0.2f; // Inner notch
//				glColor3f(colorRed, colorGreen, colorBlue);
//			}
//
//			float x = cos(angle) * radius;
//			float y = sin(angle) * radius;
//			glVertex2f(x, y);
//		}
//		glEnd();
//
//		glColor3f(1.0f, 1.0f, 1.0f); //Left eye
//		glBegin(GL_POLYGON);
//		DrawMovedCircle(0.05, -0.10f, 0.10f);
//		glEnd();
//
//		glColor3f(colorRed, colorGreen, colorBlue);; //Left eye pupil
//		glBegin(GL_POLYGON);
//		DrawMovedCircle(0.025, -0.10f, 0.10f);
//		glEnd();
//
//		glColor3f(1.0f, 1.0f, 1.0f); //Right eye
//		glBegin(GL_POLYGON);
//		DrawMovedCircle(0.05, 0.10f, 0.10f);
//		glEnd();
//
//		glColor3f(colorRed, colorGreen, colorBlue);; //Right eye pupil
//		glBegin(GL_POLYGON);
//		DrawMovedCircle(0.025, 0.10f, 0.10f);
//		glEnd();
//
//		glColor3f(1.0f, 1.0f, 1.0f); //Smile
//		glLineWidth(8.0f);
//		glBegin(GL_LINE_STRIP);
//		drawCurvedLine(0.0f, 0.0f, 0.1f, 200.0f, 340.0f);
//		glEnd();
//
//		break;
//
//	case 3: //Question3 - Anti-clockwise moving point
//		glLoadIdentity();
//
//		orbitAngle += 0.35f;
//
//		glRotatef(orbitAngle + 90.0f, 0.0f, 0.0f, 1.0f);
//		glTranslatef(0.5f, 0.0f, 0.0f);
//
//		glBegin(GL_QUADS);
//		glColor3f(1.0f, 0.0f, 0.0f);
//		glVertex2f(-0.05f, 0.05f);  // Top Left
//		glVertex2f(0.05f, 0.05f);   // Top Right (Facing Center)
//		glVertex2f(0.05f, -0.05f);  // Bottom Right
//		glVertex2f(-0.05f, -0.05f); // Bottom Left
//		glEnd();
//		break;
//
//		//Triangle version
//		//glLoadIdentity();
//
//		//orbitAngle += 0.35f;
//
//		//glRotatef(orbitAngle, 0.0f, 0.0f, 1.0f);
//		//glTranslatef(0.5f, 0.0f, 0.0f);
//
//		//glBegin(GL_TRIANGLES);
//		//glColor3f(1.0f, 0.0f, 0.0f);
//		//glVertex2f(0.05f, 0.0f);   // The "Nose" pointing away
//		//glVertex2f(-0.05f, 0.03f); // Back left
//		//glVertex2f(-0.05f, -0.03f);// Back right
//		//glEnd();
//		//break;
//
//	case 4: //Question4 - expendable red box
//		glLoadIdentity();
//		if (boxGrowth == 1) {
//			boxSize += 0.005f; // Increase size
//			if (boxSize >= 0.8f) boxGrowth = -1; // Limit max size
//		}
//		//else {
//		//	boxSize -= 0.005f; // Decrease size
//		//	if (boxSize <= 0.1f) boxGrowth = 1;  // Limit min size
//		//}
//
//		glBegin(GL_QUADS);
//		glColor3f(1.0f, 0.0f, 0.0f);
//		glVertex2f(-boxSize, boxSize);
//		glVertex2f(-boxSize, -boxSize);
//		glVertex2f(boxSize, -boxSize);
//		glVertex2f(boxSize, boxSize);
//		glEnd();
//		break;
//	case 5:
//		glBegin(GL_QUADS); //WHITE BG
//		glColor3f(0.7f, 0.7f, 1.0f); //baby blue
//		glVertex2f(-1.0f, 1.0f);
//		glColor3f(1.0f, 1.0f, 1.0f);
//		glVertex2f(-1.0f, -1.0f);
//		glVertex2f(1.0f, -1.0f);
//		glColor3f(0.7f, 0.7f, 1.0f);
//		glVertex2f(1.0f, 1.0f);
//		glEnd();
//
//		glPushMatrix();
//		glTranslatef(cloudPositionX, 0.0f, 0.0f);
//		//draw cloud 1
//		glPushMatrix();
//		glTranslatef(0.0f, 0.5f, 0.0f);
//		DrawClouds();
//		glPopMatrix();
//
//		//draw cloud 1
//		glPushMatrix();
//		glTranslatef(-0.5f, 0.7f, 0.0f);
//		glScalef(-0.8, 0.8, 0.8);
//		DrawClouds();
//		glPopMatrix();
//
//		//draw cloud 1
//		glPushMatrix();
//		glTranslatef(0.8f, 0.6f, 0.0f);
//		glScalef(-0.8, 0.5, 0.8);
//		DrawClouds();
//		glPopMatrix();
//
//		glPopMatrix();
//
//		break;
//	//case 6:
//	//	glBegin(GL_QUADS); //BG
//	//	glColor3f(0.56f, 0.7f, 0.8f);
//	//	glVertex2f(-0.8f, 0.5f);
//	//	glVertex2f(-0.8f, -0.5f);
//	//	glVertex2f(0.8f, -0.5f);
//	//	glVertex2f(0.8f, 0.5f);
//	//	glEnd();
//
//	//	glBegin(GL_TRIANGLES); //Left Horns
//	//	glColor3f(1.0f, 0.0f, 0.0f);
//	//	glVertex2f(-0.3f, 0.2f);
//	//	glVertex2f(-0.3f, 0.5f);
//	//	glVertex2f(-0.15f, 0.25f);
//	//	glEnd();
//
//	//	glBegin(GL_LINE_STRIP); //Left Horns Outlines
//	//	glColor3f(0.0f, 0.0f, 0.0f);
//	//	glVertex2f(-0.3f, 0.2f);
//	//	glVertex2f(-0.3f, 0.5f);
//	//	glVertex2f(-0.15f, 0.25f);
//	//	glEnd();
//
//	//	glBegin(GL_TRIANGLES); //Right Horns
//	//	glColor3f(1.0f, 0.0f, 0.0f);
//	//	glVertex2f(0.3f, 0.2f);
//	//	glVertex2f(0.3f, 0.5f);
//	//	glVertex2f(0.15f, 0.25f);
//	//	glEnd();
//
//	//	glBegin(GL_LINE_STRIP); //Right Horns Outlines
//	//	glColor3f(0.0f, 0.0f, 0.0f);
//	//	glVertex2f(0.3f, 0.2f);
//	//	glVertex2f(0.3f, 0.5f);
//	//	glVertex2f(0.15f, 0.25f);
//	//	glEnd();
//
//	//	glColor3f(1.0f, 1.0f, 0.6f); //Head
//	//	glBegin(GL_POLYGON);
//	//	DrawCircle(0.40);
//	//	glEnd();
//
//	//	glColor3f(0.0f, 0.0f, 0.0f); //Head outlines
//	//	glLineWidth(4.0f);
//	//	glBegin(GL_LINE_STRIP);
//	//	drawCurvedLine(0.0f, 0.0f, 0.4f, 0.0f, 360.0f);
//	//	glEnd();
//
//	//	glColor3f(0.0f, 0.0f, 0.0f); //Smile
//	//	glLineWidth(10.0f);
//	//	glBegin(GL_LINE_STRIP);
//	//	drawCurvedLine(0.0f, 0.0f, 0.21f, 200.0f, 340.0f);
//	//	glEnd();
//	//	glBegin(GL_LINE_STRIP);
//	//	drawCurvedLine(0.4f, 0.0f, 0.21f, 180.0f, 235.0f);
//	//	glEnd();
//	//	glBegin(GL_LINE_STRIP);
//	//	drawCurvedLine(-0.4f, 0.0f, 0.21f, 305.0f, 360.0f);
//	//	glEnd();
//
//	//	glBegin(GL_TRIANGLES); //Teeth
//	//	glColor3f(0.8f, 0.5f, 0.6f);
//	//	glVertex2f(-0.20f, -0.10f);
//	//	glVertex2f(-0.20f, -0.3f);
//	//	glVertex2f(-0.15f, -0.15f);
//	//	glEnd();
//	//	glBegin(GL_TRIANGLES); //Teeth
//	//	glColor3f(0.8f, 0.5f, 0.6f);
//	//	glVertex2f(0.20f, -0.10f);
//	//	glVertex2f(0.20f, -0.3f);
//	//	glVertex2f(0.15f, -0.15f);
//	//	glEnd();
//
//	//	glColor3f(1.0f, 1.0f, 1.0f); //Left eye
//	//	glBegin(GL_POLYGON);
//	//	DrawMovedCircle(0.1, -0.15f, 0.15f);
//	//	glEnd();
//
//	//	glColor3f(0.0f, 0.0f, 0.0f); //Eye outlines
//	//	glLineWidth(4.0f);
//	//	glBegin(GL_LINE_STRIP);
//	//	drawCurvedLine(-0.15f, 0.15f, 0.1f, 0.0f, 360.0f);
//	//	glEnd();
//
//	//	glColor3f(0.0f, 0.0f, 0.0f); //Left eye pupil
//	//	glBegin(GL_POLYGON);
//	//	DrawMovedCircle(0.05, -0.15f, 0.15f);
//	//	glEnd();
//
//	//	glColor3f(1.0f, 1.0f, 1.0f); //Right eye
//	//	glBegin(GL_POLYGON);
//	//	DrawMovedCircle(0.1, 0.15f, 0.15f);
//	//	glEnd();
//
//	//	glColor3f(1.0f, 0.0f, 0.0f); //Eye scar
//	//	glLineWidth(6.0f);
//	//	glBegin(GL_LINES);
//	//	glVertex2f(0.05f, 0.25f);
//	//	glVertex2f(0.3f, 0.0f);
//
//	//	glColor3f(1.0f, 0.0f, 0.0f); //Eye scar
//	//	glLineWidth(6.0f);
//	//	glBegin(GL_LINE_STRIP);
//	//	glVertex2f(0.07f, 0.325f);
//	//	glVertex2f(0.275f, 0.1f);
//	//	glVertex2f(0.23f, 0.0f);
//
//	//	glColor3f(0.0f, 0.0f, 0.0f); //Eye outlines
//	//	glLineWidth(4.0f);
//	//	glBegin(GL_LINE_STRIP);
//	//	drawCurvedLine(0.15f, 0.15f, 0.1f, 0.0f, 360.0f);
//	//	glEnd();
//
//	//	glColor3f(0.0f, 0.0f, 0.0f); //Right eye pupil
//	//	glBegin(GL_POLYGON);
//	//	DrawMovedCircle(0.05, 0.15f, 0.15f);
//	//	glEnd();
//
//	//	//glColor3f(1.0f, 0.0f, 0.5f); //Right red eye pupil
//	//	//glBegin(GL_POLYGON);
//	//	//DrawMovedCircle(0.03, 0.15f, 0.15f);
//	//	//glEnd();
//
//	//	if (effectOn == 1) {
//	//		glColor3f(1.0f, 0.0f, 0.7f); //Right red eye pupil
//	//		glBegin(GL_POLYGON);
//	//		DrawMovedCircle(0.03, -0.15f, 0.15f);
//	//		glEnd();
//	//		glColor3f(1.0f, 0.0f, 0.5f); //Right red eye pupil
//	//		glBegin(GL_POLYGON);
//	//		DrawMovedCircle(0.03, 0.15f, 0.15f);
//	//		glEnd();
//	//	}
//	//	else {
//	//		glColor3f(1.0f, 1.0f, 1.0f); //Right red eye pupil
//	//		glBegin(GL_POLYGON);
//	//		DrawMovedCircle(0.03, -0.15f, 0.15f);
//	//		glEnd();
//	//		glColor3f(0.0f, 0.0f, 0.0f); //Right red eye pupil
//	//		glBegin(GL_POLYGON);
//	//		DrawMovedCircle(0.03, -0.15f, 0.15f);
//	//		glEnd();
//	//	}
//	//	break;
//	//case 7:
//	//	glColor3f(1.0f, 1.0f, 0.0f);
//	//	glBegin(GL_POLYGON);
//	//	DrawCircle(0.67);
//	//	glEnd();
//
//	//	glColor3f(1.0f, 1.0f, 1.0f);
//	//	glBegin(GL_POLYGON);
//	//	DrawCircle(0.47);
//	//	glEnd();
//	//	glColor3f(1.0f, 0.0f, 0.0f);
//
//	//	glBegin(GL_POLYGON);
//	//	DrawMovedCircle(0.27, -0.2f, 0.0f);
//	//	glEnd();
//	//	break;
//	}
//
//
//
//
//
//	//--------------------------------
//	//	End of OpenGL drawing
//	//--------------------------------
//}
////--------------------------------------------------------------------
//
//// create a window
//int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) // called by OS 
//// HINSTANCE hInst is a window ID number // LPSTR stands for LONG POINTER TO A STRING // style of the window 
//{
//	WNDCLASSEX wc;// data structure to store how you want the class to be
//	ZeroMemory(&wc, sizeof(WNDCLASSEX));
//
//	wc.cbSize = sizeof(WNDCLASSEX);
//	wc.hInstance = GetModuleHandle(NULL); // ask Os for the id number
//	wc.lpfnWndProc = WindowProcedure; //pointer to a function
//	wc.lpszClassName = WINDOW_TITLE; // pointer to a zero terminated string
//	wc.style = CS_HREDRAW | CS_VREDRAW;
//
//	if (!RegisterClassEx(&wc)) return false;
//
//	HWND hWnd = CreateWindow(WINDOW_TITLE, WINDOW_TITLE, WS_OVERLAPPEDWINDOW,
//		CW_USEDEFAULT, CW_USEDEFAULT, 800, 800,
//		NULL, NULL, wc.hInstance, NULL);
//
//	//--------------------------------
//	//	Initialize window for OpenGL
//	//--------------------------------
//
//	HDC hdc = GetDC(hWnd);
//
//	//	initialize pixel format for the window
//	initPixelFormat(hdc);
//
//	//	get an openGL context
//	HGLRC hglrc = wglCreateContext(hdc);
//
//	//	make context current
//	if (!wglMakeCurrent(hdc, hglrc)) return false;
//
//	//--------------------------------
//	//	End initialization
//	//--------------------------------
//
//	ShowWindow(hWnd, nCmdShow);
//
//	MSG msg;
//	ZeroMemory(&msg, sizeof(msg));
//
//	while (true) // message loop
//	{
//		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
//		{
//			if (msg.message == WM_QUIT) break;
//
//			TranslateMessage(&msg);
//			DispatchMessage(&msg);
//		}
//
//		display();
//
//		SwapBuffers(hdc);
//
//		Sleep(3); //cap speed updated 2.23
//	}
//
//	UnregisterClass(WINDOW_TITLE, wc.hInstance);
//
//	return true;
//}
////--------------------------------------------------------------------