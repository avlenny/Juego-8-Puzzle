#include <SFML/Graphics.hpp>
#include <algorithm> // Para swap
#include <cstdlib>
#include <unordered_map> // para la tabla hash
#include <queue>		 // para el priority queue
#include <random>		 //para el shuffle
#include <string>
#include <vector>
#include <fstream> //para el archivo de puntajes
#include <ctime>   //para la fecha del archivo
struct Jugador
{
	std::string nombre;
	int puntaje;
};
struct Posicion
{
	int fil;
	int col;
};

struct Estado
{
	int m[3][3];

	bool operator==(const Estado &otro) const // aquí vemos si dos estados son iguales y si sus casillas coinciden
	{
		for (int i = 0; i < 3; i++)
			for (int j = 0; j < 3; j++)
				if (m[i][j] != otro.m[i][j])
					return false;
		return true;
	}

	bool operator!=(const Estado &otro) const
	{
		return !(*this == otro);
	}

	Posicion buscarVacio() const
	{
		for (int i = 0; i < 3; i++)
			for (int j = 0; j < 3; j++)
				if (m[i][j] == 0)
					return {i, j};
		return {0, 0};
	}
};

class TablaHash
{
private:
	std::unordered_map<int, Estado> tabla;

public:
	void insertar(const Estado &estado)
	{
		int hash = 0;
		// la funcion que se hara es convertir la matriz en un int grande aprovechando que cada matriz es distinta
		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				hash = hash * 10 + estado.m[i][j]; // aqui solo vamos recorriendo hasta tener nuestro int
			}
		}
		// vamos a indexar
		tabla[hash] = estado;
	}
	int encontrarClave(const Estado &estado) const
	{
		int hash = 0;
		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				hash = hash * 10 + estado.m[i][j]; // se copio el codigo de arriba para sacar el valor
			}
		}
		if (tabla.find(hash) != tabla.end())
		{ // si esta dentro o no
			return hash;
		}
		else
		{
			return -1;
		}
	}
};

class Heuristica
{
public:
	virtual ~Heuristica() = default;
	virtual int calcular(const Estado &actual, const Estado &meta) const = 0; // funcion para saber cuantos movimientos faltan para llegar a donde le toca la ficha
};

// suma para saber
class HeuristicaManhattan : public Heuristica
{
public:
	int calcular(const Estado &actual, const Estado &meta) const override
	{
		int filMeta[9], colMeta[9]; // guardo en que fil y col está cada valor en la meta
		for (int f = 0; f < 3; f++)
		{
			for (int c = 0; c < 3; c++)
			{
				filMeta[meta.m[f][c]] = f;
				colMeta[meta.m[f][c]] = c;
			}
		}

		int suma = 0;
		for (int f = 0; f < 3; f++)
		{
			for (int c = 0; c < 3; c++)
			{
				int valor = actual.m[f][c];
				if (valor == 0)
					continue; // el espacio solo no cuenta
				suma += abs(f - filMeta[valor]) + abs(c - colMeta[valor]);
			}
		}
		return suma;
	}
};

class HeuristicaHamming : public Heuristica
{
public:
	int calcular(const Estado &actual, const Estado &meta) const override
	{
		int malCol = 0; // para las piezas que no están en su lugar
		for (int f = 0; f < 3; f++)
			for (int c = 0; c < 3; c++)
				if (actual.m[f][c] != 0 && actual.m[f][c] != meta.m[f][c])
					malCol++;
		return malCol;
	}
};

class Tablero
{
private:
	Estado tablero;

public:
	Tablero()
	{ // constructor del tablero que llama a funcion de generar un tablero
		cargarTablero();
	}

	explicit Tablero(const Estado &e) : tablero(e) {} // crea un tablero a partir de un estado

	void cargarTablero(int nivel = 2)
	{ // funcion lista para usarse que cera un tablero que se puede resolver
		if (nivel == 2)
		{ // si el nivel es el dos que se genere en aleatorio de verdad(ya teniamos esta funcion)
			std::vector<int> numeros = {0, 1, 2, 3, 4, 5, 6, 7, 8};
			std::vector<int> solucion = {1, 2, 3, 4, 5, 6, 7, 8, 0};
			std::random_device rd; // plantamos semilla que es mejor que poner con rand()
			std::mt19937 g(rd());  // aqui es ese generador de numeros
			int inversiones;
			do
			{
				std::shuffle(numeros.begin(), numeros.end(), g);
				inversiones = 0;
				for (int i = 0; i < 8; i++)
				{
					if (numeros[i] == 0)
						continue;
					for (int j = i + 1; j < 9; j++)
					{
						if (numeros[j] != 0 && numeros[i] > numeros[j])
						{
							inversiones++;
						}
					}
				}
				if (numeros == solucion)
				{
					inversiones = 1; // por si nosel orden correcto no lo valga
				}
			} while (inversiones % 2 != 0); // para que se pueda resolver tiene que ser par
			int index = 0; // ahora vamos a poner el acomodo
			for (int i = 0; i < 3; i++)
			{
				for (int j = 0; j < 3; j++)
				{
					tablero.m[i][j] = numeros[index];
					index++;
				}
			}
		}
		else if (nivel == 1)
		{
			int meta[3][3] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 0}};
			for (int i = 0; i < 3; i++)
			{
				for (int j = 0; j < 3; j++)
				{
					tablero.m[i][j] = meta[i][j];
				}
			}
			// la estrategia va a ser empezar con la meta y desordenarlo
			std::random_device rd;						   // plantamos semilla
			std::mt19937 g(rd());						   // ya lo inicializamos
			std::uniform_int_distribution<int> dist(0, 3); // cuatro direcciones
			int dFil[4] = {-1, 1, 0, 0};
			int dCol[4] = {0, 0, -1, 1};
			int fil0 = 2, col0 = 2; // El 0 empieza en la esquina inferior derecha
			int movAnterior = -1;
			int pasos = 0;
			while (pasos < 12)
			{
				int dir = dist(g);														// la direccion a la que lo vamos a mover
				if ((dir == 0 && movAnterior == 1) || (dir == 1 && movAnterior == 0) || // arriba y abajo
					(dir == 2 && movAnterior == 3) || (dir == 3 && movAnterior == 2))	// izquierda derecha
					continue;

				int nFil = fil0 + dFil[dir];
				int nCol = col0 + dCol[dir];

				if (nFil >= 0 && nFil < 3 && nCol >= 0 && nCol < 3)
				{
					std::swap(tablero.m[fil0][col0], tablero.m[nFil][nCol]);
					fil0 = nFil;
					col0 = nCol;
					movAnterior = dir;
					pasos++;
				}
			}
		}
	}
	int getValor(int fila, int columna) const
	{ // funcion que nos va a servir para el swap y saber si es =0}
		return tablero.m[fila][columna];
	}
	Estado GetEstado() const
	{
		return tablero;
	}
	bool trySwaap(int filaClic, int colClic)
	{
		// aqui vamos a mover los valores
		// primero vamos a sacar la posicion del que este en c
		int fila0;
		int col0;
		for (int f = 0; f < 3; f++)
		{
			for (int c = 0; c < 3; c++)
			{
				if (tablero.m[f][c] == 0)
				{
					fila0 = f;
					col0 = c;
				}
			}
		}
		// aqui ya sabemos las dos posiciones y haremos el swap si se puede
		if (abs(filaClic - fila0) + abs(colClic - col0) == 1)
		{ // como tiene que esta estrictamente a lado tiene que estar en misma fila o col por eso da uno por lo distinto
			std::swap(tablero.m[filaClic][colClic], tablero.m[fila0][col0]);
			return true;
		}
		return false; // es decir que trataron de mover una que no estaba a lado de la vacia
	}
};
std::string obtenerFecha();
std::string obtenerFecha()
{ // aqui obtenemos la fecha por parte del sistema
	std::time_t tiempoAhora = std::time(nullptr);
	std::tm *fechaLocal = std::localtime(&tiempoAhora);
	char buffer[11];
	std::strftime(buffer, sizeof(buffer), "%d/%m/%Y", fechaLocal);
	return std::string(buffer);
}
void verificarORegistrarJugador(const std::string &nombreBuscado)
{ // aqui lo que hacemos es buscar el nombre del jugador y si no existe lo metemos
	std::ifstream archivoLectura("puntajes.txt");
	bool encontrado = false;
	if (archivoLectura.is_open())
	{
		std::string nombreLeido;
		int puntajeLeido;
		std::string fecha;
		while (std::getline(archivoLectura, nombreLeido, '|') && (archivoLectura >> puntajeLeido) && archivoLectura.ignore() && std::getline(archivoLectura, fecha))
		{
			if (nombreLeido == nombreBuscado)
			{
				encontrado = true;
				break;
			}
		}
		archivoLectura.close();
	}
	if (!encontrado)
	{
		std::ofstream archivoEscritura("puntajes.txt", std::ios::app);
		if (archivoEscritura.is_open())
		{
			archivoEscritura << nombreBuscado << "|" << 0 << "|" << obtenerFecha() << "\n";
			archivoEscritura.close();
		}
	}
}
struct RegistroArchivo {
    std::string nombre;
    int puntaje;
    std::string fecha;
};
void modificararchivo(const std::string& nombre, int nuevoPuntaje) {//pone los puntajes de los jugadores
    std::vector<RegistroArchivo> lista;
    std::ifstream archivoLectura("puntajes.txt");
    if (archivoLectura.is_open()) {
        RegistroArchivo reg;
        while (std::getline(archivoLectura, reg.nombre, '|') && 
               (archivoLectura >> reg.puntaje) && 
               archivoLectura.ignore() && 
               std::getline(archivoLectura, reg.fecha)) {
            if (reg.nombre == nombre) {
                reg.puntaje += nuevoPuntaje; 
                reg.fecha = obtenerFecha(); 
            }
            lista.push_back(reg);
        }
        archivoLectura.close();
    }
    std::ofstream archivoEscritura("puntajes.txt");
    if (archivoEscritura.is_open()) {
        for (const auto& reg : lista) {
            archivoEscritura << reg.nombre << "|" << reg.puntaje << "|" << reg.fecha << "\n";
        }
        archivoEscritura.close();
    }
}
std::vector<RegistroArchivo> cargarRegistros() {//para imprimirlos en pantalla
    std::vector<RegistroArchivo> lista;
    std::ifstream archivoLectura("puntajes.txt");
    if (archivoLectura.is_open()) {
        RegistroArchivo reg;
        while (std::getline(archivoLectura, reg.nombre, '|') &&
               (archivoLectura >> reg.puntaje) &&
               archivoLectura.ignore() &&
               std::getline(archivoLectura, reg.fecha)) {
            lista.push_back(reg);
        }
        archivoLectura.close();
    }
    return lista;
}
bool obtenerPista(const Estado &inicio, const Estado &meta, Posicion &ficha, std::string &direccion)
{
	if (inicio == meta)
		return false;
	struct Nodo
	{
		Estado e;
		int g, f;
		Posicion primero;
	};
	auto peor = [](const Nodo &a, const Nodo &b)
	{ return a.f > b.f; };
	std::priority_queue<Nodo, std::vector<Nodo>, decltype(peor)> abiertos(peor);
	std::unordered_map<int, int> mejorG;
	auto clave = [](const Estado &e)
	{
		int k = 0;
		for (int i = 0; i < 3; i++)
			for (int j = 0; j < 3; j++)
				k = k * 10 + e.m[i][j];
		return k;
	};
	HeuristicaManhattan manhattan;
	abiertos.push({inicio, 0, manhattan.calcular(inicio, meta), {-1, -1}});
	mejorG[clave(inicio)] = 0;
	int dFil[4] = {-1, 1, 0, 0}, dCol[4] = {0, 0, -1, 1};
	while (!abiertos.empty())
	{
		Nodo n = abiertos.top();
		abiertos.pop();
		if (n.e == meta)
		{ // ya tenemos el camino, nos quedamos con la primera ficha que se movio
			ficha = n.primero;
			Posicion vacio = inicio.buscarVacio();
			if (ficha.fil < vacio.fil)
				direccion = "abajo";
			else if (ficha.fil > vacio.fil)
				direccion = "arriba";
			else if (ficha.col < vacio.col)
				direccion = "derecha";
			else
				direccion = "izquierda";
			return true;
		}
		if (n.g > mejorG[clave(n.e)])
			continue; // entrada vieja de la cola
		Posicion v = n.e.buscarVacio();
		for (int k = 0; k < 4; k++)
		{
			int nf = v.fil + dFil[k], nc = v.col + dCol[k];
			if (nf < 0 || nf > 2 || nc < 0 || nc > 2)
				continue;
			Nodo hijo = n;
			std::swap(hijo.e.m[v.fil][v.col], hijo.e.m[nf][nc]);
			hijo.g = n.g + 1;
			hijo.f = hijo.g + manhattan.calcular(hijo.e, meta);
			if (n.g == 0)
				hijo.primero = {nf, nc}; // el primer movimiento de todo el camino
			int c = clave(hijo.e);
			auto it = mejorG.find(c);
			if (it == mejorG.end() || hijo.g < it->second)
			{
				mejorG[c] = hijo.g;
				abiertos.push(hijo);
			}
		}
	}
	return false;
}

int main()
{
	const sf::Color colorFondo = sf::Color(224, 140, 138); // color salmon para que sea el fondo
	const sf::Color colorRecuadros = sf::Color(162, 68, 59);
	const sf::Color colordentro = sf::Color(162, 68, 59);
	sf::Font fuente;
	if (!fuente.openFromFile("assets/fonts/Oswald-VariableFont_wght.ttf"))
	{
		return -1;
	}
	enum class EstadoJuego
	{ // aqui vamos a poder controlar la pantalla que aparece segun lo que se tenga
		MENU,
		MODOMANUAL,
		MODOIA,
		VICTORIA,
		REGISTROS
	};
	Tablero juego;
	std::vector<RegistroArchivo> listaRegistros;//para imprimir
	int nivelactual = 1;
	sf::Text titulo(fuente, "8-PUZZLE", 120);
	titulo.setFillColor(sf::Color::White);
	sf::Text manual(fuente, "Modo manual", 65);
	manual.setFillColor(sf::Color::White);
	sf::Text modoIa(fuente, "Modo IA", 65);
	modoIa.setFillColor(sf::Color::White);
	sf::RectangleShape recuadroManual({350, 100});
	recuadroManual.setFillColor(colorRecuadros);
	sf::RectangleShape recuadroIA({350, 100});
	recuadroIA.setFillColor(colorRecuadros);
	bool pidiendoNombre = false;
	std::string nombreUsuario = "";
	sf::RectangleShape recuadroNombre({350.f, 80.f});	 // recuadro de nombre
	recuadroNombre.setFillColor(sf::Color(120, 45, 38)); // Un tono un poco más oscuro para diferenciarlo
	recuadroNombre.setOrigin({175.f, 40.f});
	sf::Text textoNombre(fuente, "Nombre: ", 40);
	textoNombre.setFillColor(sf::Color::White);
	sf::RectangleShape recuadroVictoria({900.f, 400.f}); // recuadro victoria
	recuadroVictoria.setFillColor(sf::Color::White);
	recuadroVictoria.setOutlineColor(colorRecuadros);
	recuadroVictoria.setOutlineThickness(15.f);
	recuadroVictoria.setOrigin({450.f, 200.f});
	sf::Text textoVictoria(fuente, "VICTORIA!!!", 130);
	textoVictoria.setFillColor(colorRecuadros);
	sf::FloatRect limVic = textoVictoria.getLocalBounds();
	textoVictoria.setOrigin({limVic.position.x + limVic.size.x / 2.f, limVic.position.y + limVic.size.y / 2.f});
	sf::Text jugamosNuevo(fuente, "Jugar de nuevo", 40);
	sf::RectangleShape jugardeNuevo({400.f, 100});
	jugardeNuevo.setFillColor(colorRecuadros);
	sf::FloatRect limiteJugar = jugamosNuevo.getLocalBounds();
	jugamosNuevo.setOrigin({limiteJugar.position.x + limiteJugar.size.x / 2.f, limiteJugar.position.y + limiteJugar.size.y / 2.f});
	jugardeNuevo.setOrigin({200.f, 50.f});
	sf::RectangleShape recuadroNivel1({160.f, 70.f}); // para los niveles en modo manual
	recuadroNivel1.setOrigin({80.f, 35.f});
	recuadroNivel1.setFillColor(colorRecuadros);
	recuadroNivel1.setOutlineColor(sf::Color::White);
	sf::RectangleShape recuadroNivel2({160.f, 70.f});
	recuadroNivel2.setOrigin({80.f, 35.f});
	recuadroNivel2.setFillColor(colorRecuadros);
	recuadroNivel2.setOutlineColor(sf::Color::White);
	sf::Text textoNivel1(fuente, "Nivel 1", 38);
	textoNivel1.setFillColor(sf::Color::White);
	sf::FloatRect limN1 = textoNivel1.getLocalBounds();
	textoNivel1.setOrigin({limN1.position.x + limN1.size.x / 2.f, limN1.position.y + limN1.size.y / 2.f});
	recuadroNivel1.setOutlineThickness(4.f);
	sf::Text textoNivel2(fuente, "Nivel 2", 38);
	textoNivel2.setFillColor(sf::Color::White);
	sf::FloatRect limN2 = textoNivel2.getLocalBounds();
	textoNivel2.setOrigin({limN2.position.x + limN2.size.x / 2.f, limN2.position.y + limN2.size.y / 2.f});
	recuadroNivel2.setOutlineThickness(4.f);
	sf::FloatRect limites = titulo.getLocalBounds();
	titulo.setOrigin({limites.position.x + limites.size.x / 2.f, limites.position.y + limites.size.y / 2.f});
	sf::FloatRect limitesManual = manual.getLocalBounds(); // Texto de modo manual
	manual.setOrigin({limitesManual.position.x + limitesManual.size.x / 2.f, limitesManual.position.y + limitesManual.size.y / 2.f});
	recuadroManual.setOrigin({175, 50});			   // recuadro modo manual
	sf::FloatRect limitesIa = modoIa.getLocalBounds(); // modo ia texto
	modoIa.setOrigin({limitesIa.position.x + limitesIa.size.x / 2.f, limitesIa.position.y + limitesIa.size.y / 2.f});
	recuadroIA.setOrigin({172, 50});
	sf::RectangleShape recuadroregistro({350.f, 80.f});
	recuadroregistro.setFillColor(colorRecuadros);
	recuadroregistro.setOrigin({175.f,40.f});
	sf::Text registros(fuente,"Registros guardados",40);
	registros.setFillColor(sf::Color::White);
	sf::FloatRect limiregistro=registros.getGlobalBounds();
	registros.setOrigin({limiregistro.position.x + limiregistro.size.x / 2.f, limiregistro.position.y + limiregistro.size.y / 2.f});
	sf::RectangleShape saliraMenu({350.f, 80.f});
	saliraMenu.setFillColor(sf::Color::White);
	saliraMenu.setOrigin({175.f,40.f});
	sf::Text salir(fuente,"Salir",60);
	salir.setFillColor(colorRecuadros);
	sf::FloatRect limitesalir=salir.getGlobalBounds();
	salir.setOrigin({limitesalir.position.x + limitesalir.size.x / 2.f, limitesalir.position.y + limitesalir.size.y / 2.f});

	// ahora vamos a dibujar el tablero ideal pero solo en menu
	bool enMenu = true;
	int metaMenu[3][3] = {
		{1, 2, 3},
		{4, 5, 6},
		{7, 8, 0}};

	const float tamCasilla = 160.f;
	const float espacio = 10.f;
	const float inicioX = 362.5f - 250.f;
	const float inicioY = 400.f;

	sf::RectangleShape casilla({tamCasilla, tamCasilla});
	sf::RectangleShape recuadroObjetivo({1200.f, 160.f});
	recuadroObjetivo.setFillColor(colorRecuadros);
	recuadroObjetivo.setOrigin({600.f, 80.f});
	sf::Text textoObjetivo(fuente,
						   L"El objetivo del juego es ordenar las piezas de 1 a 8 realizando el desplazamiento\n"
						   L"de una pieza a la vez, utilizando el único espacio libre disponible.",
						   36);
	textoObjetivo.setFillColor(sf::Color::White);

	sf::FloatRect limObj = textoObjetivo.getLocalBounds();
	textoObjetivo.setOrigin({limObj.position.x + limObj.size.x / 2.f, limObj.position.y + limObj.size.y / 2.f});

	sf::RenderWindow window(sf::VideoMode({1450, 1200}), "Proyectiiiiiiiiiiiin");
	titulo.setPosition({window.getSize().x / 2.f, 170.f});
	manual.setPosition({window.getSize().x / 2.f + 362.5f, 450.f});
	recuadroManual.setPosition({window.getSize().x / 2.f + 362.5f, 450.f});
	modoIa.setPosition({window.getSize().x / 2.f + 362.5f, 850.f});
	recuadroIA.setPosition({window.getSize().x / 2.f + 362.5f, 850.f});
	textoObjetivo.setPosition({window.getSize().x / 2.f, 1070.f});
	recuadroObjetivo.setPosition({window.getSize().x / 2.f, 1070.f});
	recuadroNombre.setPosition({window.getSize().x / 2.f + 362.5f, 370.f});
	textoNombre.setPosition({(window.getSize().x / 2.f + 362.5f) - 160.f, 360.f});
	recuadroVictoria.setPosition({window.getSize().x / 2.f, window.getSize().y / 2.f});
	textoVictoria.setPosition({window.getSize().x / 2.f, window.getSize().y / 2.f});
	jugardeNuevo.setPosition({window.getSize().x / 2.f, window.getSize().y / 2.f + 350});
	jugamosNuevo.setPosition({window.getSize().x / 2.f, window.getSize().y / 2.f + 350});
	float centroDerX = window.getSize().x / 2.f + 362.5f;
	recuadroNivel1.setPosition({centroDerX - 95.f, 590.f});
	textoNivel1.setPosition({centroDerX - 95.f, 590.f});
	recuadroNivel2.setPosition({centroDerX + 95.f, 590.f});
	textoNivel2.setPosition({centroDerX + 95.f, 590.f});
	recuadroregistro.setPosition({window.getSize().x / 2.f + 362.5f, 720.f});
	registros.setPosition({window.getSize().x / 2.f + 362.5f, 720.f});
	saliraMenu.setPosition({window.getSize().x/2.f+362.5f,1000});
	salir.setPosition({window.getSize().x/2.f+362.5f,1000});

	const Estado metaEstado = {{{1, 2, 3}, {4, 5, 6}, {7, 8, 0}}};
	bool hayPista = false;
	sf::RectangleShape recuadroIdea({350.f, 100.f}); // boton idea
	recuadroIdea.setFillColor(colorRecuadros);
	recuadroIdea.setOrigin({175.f, 50.f});
	recuadroIdea.setPosition({centroDerX, 560.f});
	sf::Text textoIdea(fuente, "Idea", 65);
	textoIdea.setFillColor(sf::Color::White);
	sf::FloatRect limIdea = textoIdea.getLocalBounds();
	textoIdea.setOrigin({limIdea.position.x + limIdea.size.x / 2.f, limIdea.position.y + limIdea.size.y / 2.f});
	textoIdea.setPosition({centroDerX, 560.f});
	sf::RectangleShape recuadroPista({500.f, 90.f}); // mensaje para la pista
	recuadroPista.setFillColor(colorRecuadros);
	recuadroPista.setOrigin({250.f, 45.f});
	recuadroPista.setPosition({centroDerX, 700.f});
	sf::Text textoPista(fuente, "", 40);
	textoPista.setFillColor(sf::Color::White);
	auto dibujarTablero = [&](const Tablero &t)
	{
		for (int fil = 0; fil < 3; ++fil)
		{
			for (int col = 0; col < 3; ++col)
			{
				float posX = inicioX + col * (tamCasilla + espacio);
				float posY = inicioY + fil * (tamCasilla + espacio);
				casilla.setPosition({posX, posY});
				int valor = t.getValor(fil, col);
				if (valor == 0)
				{
					casilla.setFillColor(sf::Color(162, 68, 59, 90));
					window.draw(casilla);
				}
				else
				{
					casilla.setFillColor(colorRecuadros);
					window.draw(casilla);
					sf::Text num(fuente, std::to_string(valor), 75);
					num.setFillColor(sf::Color::White);
					sf::FloatRect lim = num.getLocalBounds();
					num.setOrigin({lim.position.x + lim.size.x / 2.f, lim.position.y + lim.size.y / 2.f});
					num.setPosition({posX + tamCasilla / 2.f, posY + tamCasilla / 2.f});
					window.draw(num);
				}
			}
		}
	};

	// ---------- modo IA ----------
	Tablero metaIA(metaEstado); // la meta que elige el jugador (por defecto 1-8)
	int faseIA = 0;				// 0 = elige el inicio, 1 = elige la meta, 2 = la IA resuelve
	int movimientosIA = 0;		// cuantos movimientos lleva la IA
	sf::Clock relojIA;			// para esperar 1 segundo entre movimientos
	sf::String mensajeIA = ""; // avisos para el jugador
	auto dibujarTexto = [&](const sf::String &s, unsigned int tam, float x, float y, sf::Color color = sf::Color::White) // texto centrado en x,y
	{
		sf::Text t(fuente, s, tam);
		t.setFillColor(color);
		sf::FloatRect lim = t.getLocalBounds();
		t.setOrigin({lim.position.x + lim.size.x / 2.f, lim.position.y + lim.size.y / 2.f});
		t.setPosition({x, y});
		window.draw(t);
	};
	auto botonIA = [&](float y) // copia del boton "Idea" puesta a la altura y
	{
		sf::RectangleShape boton = recuadroIdea;
		boton.setPosition({centroDerX, y});
		return boton;
	};
	auto dibujarBotonIA = [&](float y, const sf::String &texto)
	{
		window.draw(botonIA(y));
		dibujarTexto(texto, 50, centroDerX, y);
	};
	window.setFramerateLimit(60);
	EstadoJuego estadoActual = EstadoJuego::MENU;
	while (window.isOpen())
	{
		while (const std::optional event = window.pollEvent())
		{
			if (event->is<sf::Event::Closed>())
			{
				window.close();
			}
			if (const auto *clic = event->getIf<sf::Event::MouseButtonPressed>())
			{ ////detectar clic en general
				if (clic->button == sf::Mouse::Button::Left)
				{																	 // AQUI SE DETECTA TODOS LOS CLICS DENTRO DE MENUUU
					sf::Vector2f posMouse = window.mapPixelToCoords(clic->position); // sacamos la posicion del mouse para luego checar si esta en algun recuadro
					if(estadoActual==EstadoJuego::REGISTROS){
						if(saliraMenu.getGlobalBounds().contains(posMouse)){
							estadoActual=EstadoJuego::MENU;
						}
					}
					if (estadoActual == EstadoJuego::MENU)
					{
						if(recuadroregistro.getGlobalBounds().contains(posMouse)){
							listaRegistros=cargarRegistros();
							estadoActual=EstadoJuego::REGISTROS;
						}
						if (recuadroManual.getGlobalBounds().contains(posMouse))
						{
							pidiendoNombre = true;
						}
						else if (recuadroIA.getGlobalBounds().contains(posMouse))
						{
							juego.cargarTablero(nivelactual);
							estadoActual = EstadoJuego::MODOIA;
						}
						if (recuadroNivel1.getGlobalBounds().contains(posMouse))
						{
							nivelactual = 1;
							recuadroNivel1.setOutlineThickness(4.f);
							recuadroNivel2.setOutlineThickness(0.f);
						}
						else if (recuadroNivel2.getGlobalBounds().contains(posMouse))
						{
							nivelactual = 2;
							recuadroNivel2.setOutlineThickness(4.f);
							recuadroNivel1.setOutlineThickness(0.f);
						}
					}
					else if (estadoActual == EstadoJuego::MODOMANUAL)
					{
						if (recuadroIdea.getGlobalBounds().contains(posMouse))
						{
							Posicion ficha;
							std::string direccion;
							if (obtenerPista(juego.GetEstado(), metaEstado, ficha, direccion))
								textoPista.setString("Mueve el " + std::to_string(juego.getValor(ficha.fil, ficha.col)) + " hacia " + direccion);
							else
								textoPista.setString(L"Ya está ordenado");
							sf::FloatRect limPista = textoPista.getLocalBounds();
							textoPista.setOrigin({limPista.position.x + limPista.size.x / 2.f, limPista.position.y + limPista.size.y / 2.f});
							textoPista.setPosition({centroDerX, 700.f});
							hayPista = true;
						}
						else
						{
							for (int fil = 0; fil < 3; ++fil)
							{
								for (int col = 0; col < 3; ++col)
								{
									casilla.setPosition({inicioX + col * (tamCasilla + espacio), inicioY + fil * (tamCasilla + espacio)});
									if (casilla.getGlobalBounds().contains(posMouse) && juego.trySwaap(fil, col))
									{
										hayPista = false;
										if (juego.GetEstado() == metaEstado){
											estadoActual = EstadoJuego::VICTORIA;
											modificararchivo(nombreUsuario,100);
										}
									}
								}
							}
						}
					}
					else if (estadoActual == EstadoJuego::MODOIA && faseIA < 2)
					{
						Tablero &editado = (faseIA == 0) ? juego : metaIA; // el tablero que se esta acomodando
						mensajeIA = "";
						if (botonIA(560).getGlobalBounds().contains(posMouse)) // "Aleatorio" o "Restablecer"
						{
							if (faseIA == 0)
								editado.cargarTablero(nivelactual);
							else
								editado = Tablero(metaEstado);
						}
						else if (botonIA(700).getGlobalBounds().contains(posMouse)) // "Siguiente" o "Resolver"
						{
							if (faseIA == 0)
								faseIA = 1;
							else if (juego.GetEstado() == metaIA.GetEstado())
								mensajeIA = "El inicio ya es igual a la meta";
							else
							{
								faseIA = 2;
								movimientosIA = 0;
								relojIA.restart(); // se ve el inicio 1 segundo antes del primer movimiento
							}
						}
						else // si no fue un boton, tal vez fue una ficha: mismo recorrido del modo manual
						{
							for (int fil = 0; fil < 3; ++fil)
								for (int col = 0; col < 3; ++col)
								{
									casilla.setPosition({inicioX + col * (tamCasilla + espacio), inicioY + fil * (tamCasilla + espacio)});
									if (casilla.getGlobalBounds().contains(posMouse))
										editado.trySwaap(fil, col);
								}
						}
					}
					else if (estadoActual == EstadoJuego::VICTORIA && jugardeNuevo.getGlobalBounds().contains(posMouse))
					{
						hayPista = false;
						pidiendoNombre = false;
						nombreUsuario.clear();
						textoNombre.setString("Nombre: ");
						estadoActual = EstadoJuego::MENU;
					}
				}
			}
			if (estadoActual == EstadoJuego::MENU && pidiendoNombre)
			{

				if (const auto *texto = event->getIf<sf::Event::TextEntered>())
				{
					if (texto->unicode == 13) // confirmamos y entramos al modo manual
					{
						if (!nombreUsuario.empty())
						{
							verificarORegistrarJugador(nombreUsuario);
							juego.cargarTablero(nivelactual); // por ahora
							estadoActual = EstadoJuego::MODOMANUAL;
						}
					}
					else if (texto->unicode == 8)
					{ // borrar última letra
						if (!nombreUsuario.empty())
						{
							nombreUsuario.pop_back();
						}
					}
					else if (texto->unicode >= 32 && texto->unicode < 128)
					{
						if (nombreUsuario.size() < 12)
						{
							nombreUsuario += static_cast<char>(texto->unicode);
						}
					}
					textoNombre.setString("Nombre: " + nombreUsuario);
				}
			}
		}

	if (estadoActual == EstadoJuego::MENU)
	{
		window.clear(colorFondo);
		window.draw(titulo);
		window.draw(recuadroManual);
		window.draw(manual);
		window.draw(recuadroIA);
		window.draw(modoIa);
		window.draw(recuadroObjetivo);
		window.draw(textoObjetivo);
		window.draw(recuadroNivel1);
		window.draw(recuadroNivel2);
		window.draw(textoNivel1);
		window.draw(textoNivel2);
		window.draw(recuadroregistro);
		window.draw(registros);
		// aqui vamos a dibujar el recuadro ESTATICO
		for (int fil = 0; fil < 3; ++fil)
		{
			for (int col = 0; col < 3; ++col)
			{
				float posX = inicioX + col * (tamCasilla + espacio); // aqui vamos sabiendo la posicion de cada recuadro
				float posY = inicioY + fil * (tamCasilla + espacio);

				casilla.setPosition({posX, posY});

				if (metaMenu[fil][col] == 0)
				{
					casilla.setFillColor(sf::Color(162, 68, 59, 90));
					window.draw(casilla);
				}
				else
				{
					casilla.setFillColor(colorRecuadros);
					window.draw(casilla);
					sf::Text num(fuente, std::to_string(metaMenu[fil][col]), 75);
					num.setFillColor(sf::Color::White);
					sf::FloatRect lim = num.getLocalBounds();
					num.setOrigin({lim.position.x + lim.size.x / 2.f, lim.position.y + lim.size.y / 2.f});
					num.setPosition({posX + tamCasilla / 2.f, posY + tamCasilla / 2.f});

					window.draw(num);
				}
			}
		}
		if (pidiendoNombre == true)
		{
			window.draw(recuadroNombre);
			window.draw(textoNombre);
		}
	}
	if (estadoActual == EstadoJuego::MODOIA)
	{
		window.clear(colorFondo);
		window.draw(titulo);
		if (faseIA == 2 && relojIA.getElapsedTime().asSeconds() >= 1.f) // cada segundo A* da el siguiente movimiento (misma funcion de la pista)
		{
			relojIA.restart();
			Posicion ficha;
			std::string direccion;
			if (juego.GetEstado() == metaIA.GetEstado()) // ya quedo resuelto
			{
				faseIA = 0;
				metaIA = Tablero(metaEstado);
				estadoActual = EstadoJuego::VICTORIA;
			}
			else if (obtenerPista(juego.GetEstado(), metaIA.GetEstado(), ficha, direccion))
			{
				juego.trySwaap(ficha.fil, ficha.col);
				movimientosIA++;
			}
			else
			{
				faseIA = 0;
				mensajeIA = L"No hay solución";
			}
		}
		dibujarTablero(faseIA == 1 ? metaIA : juego);
		if (faseIA < 2)
		{
			dibujarTexto(faseIA == 0 ? "Elige el inicio" : "Elige la meta", 50, centroDerX, 440);
			dibujarBotonIA(560, faseIA == 0 ? "Aleatorio" : "Restablecer");
			dibujarBotonIA(700, faseIA == 0 ? "Siguiente" : "Resolver");
			dibujarTexto(mensajeIA, 36, centroDerX, 800, sf::Color(120, 45, 38));
		}
		else
			dibujarTexto("Movimientos: " + std::to_string(movimientosIA), 50, centroDerX, 560);
	}
	else if (estadoActual == EstadoJuego::MODOMANUAL)
	{
		window.clear(colorFondo);
		window.draw(titulo);
		dibujarTablero(juego);
		window.draw(recuadroIdea);
		window.draw(textoIdea);
		if (hayPista)
		{
			window.draw(recuadroPista);
			window.draw(textoPista);
		}
	}
	if (estadoActual == EstadoJuego::VICTORIA)
	{
		window.clear(colorFondo);
		window.draw(titulo);
		window.draw(recuadroVictoria);
		window.draw(textoVictoria);
		window.draw(jugardeNuevo);
		window.draw(jugamosNuevo);
	}
	if(estadoActual==EstadoJuego::REGISTROS){	
			window.clear(colorFondo);
			window.draw(titulo);
			dibujarTexto("JUGADOR", 45, 360.f, 300.f, colorRecuadros);
    		dibujarTexto("PUNTAJE", 45, 725.f, 300.f, colorRecuadros);
    		dibujarTexto("FECHA", 45, 1090.f, 300.f, colorRecuadros);

    		float inicioY = 380.f;
    		float saltoY = 60.f;

    		for (size_t i = 0; i < listaRegistros.size(); ++i) {
        			float posY = inicioY + i * saltoY;
        			dibujarTexto(listaRegistros[i].nombre, 38, 360.f, posY);
        			dibujarTexto(std::to_string(listaRegistros[i].puntaje), 38, 725.f, posY);
        			dibujarTexto(listaRegistros[i].fecha, 38, 1090.f, posY);
    			}
				window.draw(saliraMenu);
				window.draw(salir);
	}
	window.display();
}
return 0;
}