#include <windows.h>
#include <string>
#include <vector>
#include <sstream>
#include <ctime>
#include <cstdlib>
#include <algorithm>//para el uso de remove_if
#include <fstream>//libreria para leer y escribir en el archivo de excel
#include <gdiplus.h>
using namespace Gdiplus;
#pragma comment(lib, "gdiplus.lib")

//identificadores de los items para el menu
#define IDM_BUSCAR 1
#define IDM_HISTORIAL 2
#define IDM_AGREGAR 3
#define IDM_ELIMINAR 4
#define IDM_GUARDAR 5
#define IDC_OUTPUT_EDIT 100

struct Vinilo {
	std::string titulo;
	std::string artista;
	std::string genero;
	std::string ano;
	std::string precio;
	std::string codigo;
};

std::vector<Vinilo> vinilos;

//funciones:
void AddMenu(HWND);
std::string generarCodigo();
bool EsNumerico(const char* str);
void mostrarVinilos(HWND hWnd);
bool archVacio(const std::string&nomarch);
void guardarVinilos(const std::vector<Vinilo>& data);
void mostrarHistorial();
void buscar(const std::string& titulo);

HWND hEditTitle, hEditArtist, hEditGenre, hEditYear, hEditPrice,hOutput;
HMENU hMenu;
HBRUSH hBrushStatic,hBrushEdit;
HFONT HMonofont;

LRESULT CALLBACK WndProc(HWND hwnd, UINT Message, WPARAM wParam, LPARAM lParam);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
	ULONG_PTR gdiplusToken;
	GdiplusStartupInput gdiplusStartupInput;
	GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

	WNDCLASSEX wc;
	HWND hwnd;
	MSG msg;

	memset(&wc,0,sizeof(wc));
	wc.cbSize         = sizeof(WNDCLASSEX);
	wc.lpfnWndProc    = WndProc;
	wc.hInstance      = hInstance;
	wc.hCursor        = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = NULL;//cambia a NULL para que windows no pinte nada automaticamente
	wc.lpszClassName = "WindowClass";
	wc.hIcon         = LoadIcon(NULL, IDI_APPLICATION);
	wc.hIconSm       = LoadIcon(NULL, IDI_APPLICATION);

	if(!RegisterClassEx(&wc)) {
		MessageBox(NULL, "Window Registration Failed!","Error!",MB_ICONEXCLAMATION|MB_OK);
		return 0;
	}

	hwnd = CreateWindowEx(WS_EX_CLIENTEDGE,"WindowClass","Tienda de Vinilos",
	                      WS_VISIBLE | WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX| WS_CLIPCHILDREN,
	                      CW_USEDEFAULT,
	                      CW_USEDEFAULT,
	                      700,
	                      480,
	                      NULL,NULL,hInstance,NULL);

	if(hwnd == NULL) {
		MessageBox(NULL, "Window Creation Failed!","Error!",MB_ICONEXCLAMATION|MB_OK);
		return 0;
	}

	while(GetMessage(&msg, NULL, 0, 0) > 0) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	GdiplusShutdown(gdiplusToken);
	return msg.wParam;
}

Image* backgroundImage=NULL;

LRESULT CALLBACK WndProc(HWND hwnd, UINT Message, WPARAM wp, LPARAM lParam) {
	int x,y,wop,hop,wbox,hbox;
	x=50;
	y=100;
	wop=55;//with_field
	hop=25;//height_field
	wbox=190;//width_text area
	hbox=23;//height_text area

	int xtxt,ytxt;
	xtxt=x+wop;

	switch(Message) {
		case WM_CREATE: {
			hBrushStatic = CreateSolidBrush(RGB(40, 40, 40));  // color de fondo para STATIC
			hBrushEdit = CreateSolidBrush(RGB(255, 255, 255));     // color de fondo para EDIT
			HMonofont = CreateFont(
			                16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
			                ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
			                DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN,
			                "Courier New");

			SendMessage(hOutput, WM_SETFONT, (WPARAM)HMonofont, TRUE);//añadiendo nueva fuente para el campo de texto del output

			AddMenu(hwnd);

			CreateWindow("STATIC", " Titulo:", WS_VISIBLE | WS_CHILD, x, y, wop, hop, hwnd, NULL, NULL, NULL);//fied
			hEditTitle = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, xtxt, y, wbox, hbox, hwnd, NULL, NULL, NULL);//textbox

			CreateWindow("STATIC", " Artista:", WS_VISIBLE | WS_CHILD, x, y+50, wop, hop, hwnd, NULL, NULL, NULL);//field
			hEditArtist = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, xtxt, y+50, wbox, hbox, hwnd, NULL, NULL, NULL);//textbox

			CreateWindow("STATIC", " Genero:", WS_VISIBLE | WS_CHILD, x, y+100, wop, hop, hwnd, NULL, NULL, NULL);//field
			hEditGenre = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, xtxt, y+100, wbox, hbox, hwnd, NULL, NULL, NULL);//textbox

			CreateWindow("STATIC", " Anio:", WS_VISIBLE | WS_CHILD, x, y+150, wop, hop, hwnd, NULL, NULL, NULL);//field
			hEditYear = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, xtxt, y+150, wbox, hbox, hwnd, NULL, NULL, NULL);//textbox

			CreateWindow("STATIC", " Precio:", WS_VISIBLE | WS_CHILD, x, y+200, wop, hop, hwnd, NULL, NULL, NULL);//field
			hEditPrice = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, xtxt, y+200, wbox, hbox, hwnd, NULL, NULL, NULL);//textbox

			hOutput = CreateWindow(
			              "EDIT",
			              "",
			              WS_VISIBLE | WS_CHILD | WS_BORDER | ES_MULTILINE |
			              ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL | WS_CLIPSIBLINGS,
			              x+wop+wbox+30, 20, 350, 400,
			              hwnd,
			              (HMENU)100,  // ID único
			              NULL,
			              NULL
			          );

			// Configuración adicional crítica
			SendMessage(hOutput, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(5, 5));
			SendMessage(hOutput, EM_SETLIMITTEXT, 0, 0);
			// Luego de creado, añadir el scroll

			ShowScrollBar(hOutput, SB_VERT, TRUE);

			backgroundImage = Image::FromFile(L"wallpaper.jpg");
			if (!backgroundImage || backgroundImage->GetLastStatus() != Ok) {
				MessageBoxW(hwnd, L"Failed to load image", L"Error", MB_ICONERROR);
				delete backgroundImage;
				backgroundImage = NULL;
			}
			break;
		}

		case WM_COMMAND: {
			Vinilo v;
			switch(wp) {
				case 1:{//buscar
					char tituloB[100];
					//guardar el titulo para buscar
					GetWindowText(hEditTitle, tituloB, 100);
					  std::string tituloStr = tituloB; // Variable explícita
					buscar(tituloStr);
					//limpiar todas las cajas en caso de ser necesario
					SetWindowText(hEditTitle, "");
					SetWindowText(hEditArtist, "");
					SetWindowText(hEditGenre, "");
					SetWindowText(hEditYear, "");
					SetWindowText(hEditPrice, "");

					break;
				}
				case 2://historial
					mostrarHistorial();
					break;
				case 3://agregar
					char titulo[100], artista[100], genero[100], ano[10], precio[20];
					//guardar los datos ingresados por el usuario en las cajas de texto
					GetWindowText(hEditTitle, titulo, 100);
					GetWindowText(hEditArtist, artista, 100);
					GetWindowText(hEditGenre, genero, 100);
					GetWindowText(hEditYear, ano, 10);
					GetWindowText(hEditPrice, precio, 20);

					// Validación básica de campos vacíos
					if (strlen(titulo) == 0 || strlen(artista) == 0 || strlen(genero) == 0 ||
					        strlen(ano) == 0 || strlen(precio) == 0) {
						MessageBox(hwnd, "Por favor complete todos los campos", "Error", MB_OK | MB_ICONERROR);
						break;
					}

					if(!(EsNumerico(ano)&&EsNumerico(precio))) {
						MessageBox(hwnd, "Valor ingresado no valido", "Error", MB_OK | MB_ICONERROR);
						break;
					}

					v.titulo = titulo;
					v.artista = artista;
					v.genero = genero;
					v.ano = ano;
					v.precio = precio;
					v.codigo = generarCodigo();

					vinilos.push_back(v);
					mostrarVinilos(hwnd);

					//limpiar las cajas de texto
					SetWindowText(hEditTitle, "");
					SetWindowText(hEditArtist, "");
					SetWindowText(hEditGenre, "");
					SetWindowText(hEditYear, "");
					SetWindowText(hEditPrice, "");
					break;
				case 4: { //eliminar
					//guardar los datos ingresados por el usuario en las cajas de texto
					GetWindowText(hEditTitle, titulo, 100);
					GetWindowText(hEditArtist, artista, 100);
					GetWindowText(hEditGenre, genero, 100);

					if (strlen(titulo) == 0 || strlen(artista) == 0 || strlen(genero) == 0) {
						MessageBox(hwnd, "Para poder eliminar un elemento se necesita almenos el titulo y el artista", "Error", MB_OK | MB_ICONERROR);
						break;
					}

					std::string titleToDelete = titulo;
					std::string artistToDelete = artista;

					// Remove all matching records
					vinilos.erase(
					    std::remove_if(vinilos.begin(), vinilos.end(),//delimitar el espacio para buscar en donde va eliminar
					[titleToDelete, artistToDelete](const Vinilo& v) { //variables a comparar
						return v.titulo == titleToDelete && v.artista == artistToDelete;
					}),//comparación
					vinilos.end()//terminar el recorrido de comparación
					);

					// actualizar la lista temporal
					mostrarVinilos(hwnd);

					// Clear the input fields
					SetWindowText(hEditTitle, "");
					SetWindowText(hEditArtist, "");
					SetWindowText(hEditGenre, "");
					SetWindowText(hEditYear, "");
					SetWindowText(hEditPrice, "");
					break;
				}
				case 5://guardar
					guardarVinilos(vinilos);
					MessageBox(hwnd, "Informacion guardada.", "Información", MB_OK | MB_ICONINFORMATION);

					break;
			}
			break;
		}

		case WM_CTLCOLORSTATIC: {
			HDC hdcStatic = (HDC)wp;
			SetTextColor(hdcStatic, RGB(255, 255, 255));      // Color del texto
			SetBkMode(hdcStatic, TRANSPARENT);            // Fondo transparente
			return (INT_PTR)hBrushStatic;                 // Devolver brush de fondo
		}
		case WM_CTLCOLOREDIT: {
			if ((HWND)lParam == hOutput) {  // Solo aplicar al control de output
				HDC hdcEdit = (HDC)wp;
				SetTextColor(hdcEdit, RGB(0, 0, 0));
				SetBkColor(hdcEdit, RGB(255, 255, 255));
				return (INT_PTR)hBrushEdit;
			}
			break;
		}


		case WM_MEASUREITEM: {
			MEASUREITEMSTRUCT* mis = (MEASUREITEMSTRUCT*)lParam;
			if (mis->CtlType == ODT_MENU) {
				HDC hdc = GetDC(hwnd);
				SIZE size;
				const char* text = (const char*)mis->itemData;
				GetTextExtentPoint32A(hdc, text, strlen(text), &size);
				ReleaseDC(hwnd, hdc);

				mis->itemWidth = size.cx + 10; // añadir relleno al boton por los lados
				mis->itemHeight = size.cy + 10;// añadir relleno al boton arriba y abajo del texto
				return TRUE;
			}
			break;
		}

		case WM_DRAWITEM: {
			DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)lParam;

			if (dis->CtlType == ODT_MENU) {
				const char* text = (const char*)dis->itemData;
				int len = strlen(text);

				HBRUSH hBrush;
				COLORREF textColor;

				if (dis->itemState & ODS_SELECTED) {
					HBRUSH customBrush = CreateSolidBrush(RGB(38, 38, 38)); // tu color personalizado
					hBrush = customBrush;
					textColor = GetSysColor(COLOR_HIGHLIGHTTEXT);
				} else {
					hBrush = GetSysColorBrush(COLOR_MENU);
					textColor = GetSysColor(COLOR_MENUTEXT);
				}

				//  Rellena el fondo
				FillRect(dis->hDC, &dis->rcItem, hBrush);

				//  Dibuja borde negro solamente
				HPEN hPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
				HPEN hOldPen = (HPEN)SelectObject(dis->hDC, hPen);
				HBRUSH hOldBrush = (HBRUSH)SelectObject(dis->hDC, GetStockObject(NULL_BRUSH));

				Rectangle(dis->hDC, dis->rcItem.left, dis->rcItem.top,
				          dis->rcItem.right, dis->rcItem.bottom);

				SelectObject(dis->hDC, hOldPen);
				SelectObject(dis->hDC, hOldBrush);
				DeleteObject(hPen);

				//  Dibuja el texto
				SetBkMode(dis->hDC, TRANSPARENT);
				SetTextColor(dis->hDC, textColor);

				RECT textRect = dis->rcItem;
				DrawTextA(dis->hDC, text, len, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

				return TRUE;
			}

			break;
		}

		case WM_MENUCHAR: {
			// This ensures keyboard navigation works with owner-drawn menus
			return MNC_CLOSE << 16;
		}

		case WM_PAINT: {
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hwnd, &ps);

			// 1. Dibujar fondo solo en áreas no cubiertas por controles
			if (backgroundImage) {
				Graphics graphics(hdc);
				ColorMatrix matrix = {
					1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
					0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
					0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
					0.0f, 0.0f, 0.0f, 0.75f, 0.0f,  // Opacidad 75%
					0.0f, 0.0f, 0.0f, 0.0f, 1.0f
				};

				ImageAttributes attr;
				attr.SetColorMatrix(&matrix);

				RECT rc;
				GetClientRect(hwnd, &rc);

				// Excluir el área del control EDIT
				ExcludeClipRect(hdc,
				                x+wop+wbox+30, 20,
				                x+wop+wbox+30 + 300, 20 + 400);

				graphics.DrawImage(
				    backgroundImage,
				    Rect(0, 0, rc.right, rc.bottom),
				    0, 0, backgroundImage->GetWidth(), backgroundImage->GetHeight(),
				    UnitPixel,
				    &attr
				);

				// Restaurar región de recorte
				SelectClipRgn(hdc, NULL);
			}

			// 2. Los controles se dibujarán automáticamente
			EndPaint(hwnd, &ps);
			return 0;
		}

		case WM_PRINTCLIENT: {
			if (backgroundImage) {
				HDC hdc = (HDC)wp;
				Graphics graphics(hdc);
				ColorMatrix matrix = {
					1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
					0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
					0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
					0.0f, 0.0f, 0.0f, 0.75f, 0.0f,  // Opacidad 75%
					0.0f, 0.0f, 0.0f, 0.0f, 1.0f
				};

				ImageAttributes attr;
				attr.SetColorMatrix(&matrix);

				RECT rc;
				GetClientRect(hwnd, &rc);

				// Excluir el área del control EDIT
				ExcludeClipRect(hdc,
				                x+wop+wbox+30, 20,
				                x+wop+wbox+30 + 300, 20 + 400);

				graphics.DrawImage(
				    backgroundImage,
				    Rect(0, 0, rc.right, rc.bottom),
				    0, 0, backgroundImage->GetWidth(), backgroundImage->GetHeight(),
				    UnitPixel,
				    &attr
				);

				// Restaurar región de recorte
				SelectClipRgn(hdc, NULL);
			}
			return 0;
		}


		case WM_ERASEBKGND:
			return 1; // indica que ya manejaste el borrado

		case WM_SIZE:
			InvalidateRect(hwnd, NULL, TRUE); // ← ¡clave!
			return 0;


		case WM_DESTROY: {
			PostQuitMessage(0);
			DeleteObject(hBrushStatic);
			DeleteObject(hBrushEdit);
			DeleteObject(HMonofont);//free the memory of the space used by the new font

			break;
		}

		default:
			return DefWindowProc(hwnd, Message, wp, lParam);
	}
	return 0;
}

void AddMenu(HWND hwnd) {
	hMenu= CreateMenu();
	//agregando las opciones que estaran dentro del menu
	AppendMenu(hMenu,MF_OWNERDRAW,IDM_BUSCAR,"Buscar");
	AppendMenu(hMenu,MF_OWNERDRAW,IDM_HISTORIAL,"Historial");
	AppendMenu(hMenu,MF_OWNERDRAW,IDM_AGREGAR,"Agregar");
	AppendMenu(hMenu,MF_OWNERDRAW,IDM_ELIMINAR,"Eliminar");
	AppendMenu(hMenu,MF_OWNERDRAW,IDM_GUARDAR,"Guardar");

	SetMenu(hwnd,hMenu);
}

std::string generarCodigo() {
	std::string codigo = "";
	for (int i = 0; i < 6; i++) {
		codigo += '0' + rand() % 10;
	}
	return codigo;
}

bool EsNumerico(const char* str) {

	if (str == nullptr || *str == '\0') return false; // vacío
	while (*str) {
		if (*str < '0' || *str > '9') return false;//valor no numerico
		str++;
	}
	return true;
}


void mostrarVinilos(HWND hWnd) {
	std::stringstream ss;
	for (size_t i = 0; i < vinilos.size(); i++) {
		ss << "Vinilo #" << i + 1 << ":\r\n";
		ss << "Titulo: " << vinilos[i].titulo << "\r\n";
		ss << "Artista: " << vinilos[i].artista << "\r\n";
		ss << "Genero: " << vinilos[i].genero << "\r\n";
		ss << "Anio: " << vinilos[i].ano << "\r\n";
		ss << "Precio: $" << vinilos[i].precio << "\r\n";
		ss << "Codigo: " << vinilos[i].codigo << "\r\n";
		ss << "-----------------------------\r\n";
	}

	SetWindowText(hOutput, "");
	UpdateWindow(hOutput); // Limpia primero
	SetWindowText(hOutput, ss.str().c_str()); // Luego establece el nuevo texto
}

bool archVacio(const std::string&nomarch) {
	std::ifstream file(nomarch, std::ios::ate | std::ios::binary);  // Abre en modo binario
	return !file || file.tellg() == 0;
}

void guardarVinilos(const std::vector<Vinilo>& data) {
	const std::string nomArch = "data.csv";
	std::ofstream outputFile(nomArch,std::ios::app);//abrir o crear en caso de que no exista el archivo CSV

	if (!outputFile.is_open()) {
		MessageBox(NULL, "No se pudo modificar el archivo!", "Error", MB_ICONERROR);
		return;
	}

	//fila principal
	if(archVacio(nomArch)) {
		outputFile << "Titulo,Artista,Genero,Anio,Precio,Codigo,Cantidad de productos\n";
	} else {
		//escribir una linea de separacion en el archivo en caso de que el archivo exista y no este vacio
		outputFile << "\nTitulo,Artista,Genero,Anio,Precio,Codigo,Cantidad de productos\n";
	}

	double precio=0;//total de gastos
	int cantidad;//total de productos

	// escribir datos en el csv
	for (const auto& vinilo : data) {
		outputFile << vinilo.titulo << ","
		           << vinilo.artista << ","
		           << vinilo.genero << ","
		           << vinilo.ano << ","
		           << vinilo.precio << ","
		           << vinilo.codigo << "\n";
		precio+= std::stod(vinilo.precio);
		cantidad++;
	}

	outputFile << "Total,--,--,--,"<<precio<<",--,"<<cantidad-1<<"\n";

	// verificar que se haya completado el proceso correctamente
	if (!outputFile.good()) {
		MessageBox(NULL, "Error, no se guardo la informacion ingresada!", "Error", MB_ICONERROR);
		outputFile.close();
		return;
	}

	outputFile.close();//cerrar archivo CSV

	MessageBox(NULL, "CSV creado correctamente!", "Success", MB_ICONINFORMATION);
}

void mostrarHistorial() {
	const std::string nomArch = "data.csv";
	std::ifstream file(nomArch);//abrir la hoja de excell

	if (!file.is_open()) {
		MessageBox(NULL, "No se pudo abrir el archivo CSV", "Error", MB_ICONERROR);
		return;
	}

	std::stringstream buffer;
	std::string linea;

	while (std::getline(file, linea)) {
		if (linea.empty()) continue;//leer el archivo e imprimirlo en el cuadro de texto

		std::vector<std::string> columnas;
		std::stringstream ss(linea);
		std::string celda;

		while (std::getline(ss, celda, ',')) {//guardando los datos de cada celda en el vector columnas
			columnas.push_back(celda);
		}

		if (columnas.size() >= 6) {
			buffer << columnas[0] << " | "  // Título
			       << columnas[1] << " | "  // Artista
			       << columnas[2] << " | "  // Género
			       << columnas[3] << " | "  // Año
			       << columnas[4] << " | "  // Precio
			       << columnas[5] << "\r\n\n"; // Código
		}
	}

	file.close();  // <- Aquí cerramos el archivo
	SetWindowText(hOutput, buffer.str().c_str());
}

void buscar(const std::string& titulo) {
	const std::string nomArch = "data.csv";
	std::ifstream file(nomArch);

	if (!file.is_open()) {
		MessageBox(NULL, "No se pudo abrir el archivo CSV", "Error", MB_ICONERROR);
		return;
	}

	std::stringstream buffer;
	std::string linea;
	bool encontrado = false;

	buffer << "Resultados para: " << titulo << "\r\n\r\n";

	while (std::getline(file, linea)) {
		if (linea.empty()) continue;

		std::vector<std::string> columnas;
		std::stringstream ss(linea);
		std::string celda;

		while (std::getline(ss, celda, ',')) {
			columnas.push_back(celda);
		}

		// Buscar coincidencias en el título (columna 0)
		if (columnas.size() >= 6 && columnas[0] == titulo) {
			buffer << "Titulo: " << columnas[0] << "\r\n"
			       << "Artista: " << columnas[1] << "\r\n"
			       << "Genero: " << columnas[2] << "\r\n"
			       << "Anio: " << columnas[3] << "\r\n"
			       << "Precio: $" << columnas[4] << "\r\n"
			       << "Codigo: " << columnas[5] << "\r\n"
			       << "---------------------------\r\n";
			encontrado = true;
			break;
		}
	}

	file.close();

	if (!encontrado) {
		buffer << "No se encontró el vinilo '" << titulo << "'";
	}

	SetWindowText(hOutput, buffer.str().c_str());
}