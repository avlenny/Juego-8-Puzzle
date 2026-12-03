#include <SFML/Graphics.hpp>
#include <algorithm> // Para swap
#include <cstdlib>
#include <unordered_map>  // para la tabla hash
#include <queue>  // para el priority queue
#include <random> //para el shuffle
#include <string>
#include <vector>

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

	bool operator!=(const Estado &otro) const { 
		return !(*this == otro); 
	}

	Posicion buscarVacio() const {
		for (int i = 0; i < 3; i++)
			for (int j = 0; j < 3; j++)
				if (m[i][j] == 0)
					return {i, j};
		return {0, 0};
	}

};

class TablaHash{
	private:
	std::unordered_map<int,Estado>tabla;
	public:
		void insertar(const Estado& estado){
			int hash=0;
			//la funcion que se hara es convertir la matriz en un int grande aprovechando que cada matriz es distinta
			for(int i=0;i<3;i++){
				for(int j=0;j<3;j++){
					hash=hash*10+estado.m[i][j];//aqui solo vamos recorriendo hasta tener nuestro int

				}
			}
			//vamos a indexar
			tabla[hash]=estado;
		}
		int encontrarClave(const Estado &estado)const{
			int hash=0;
				for(int i=0;i<3;i++){
				for(int j=0;j<3;j++){
					hash=hash*10+estado.m[i][j];//se copio el codigo de arriba para sacar el valor

				}
			}
			if(tabla.find(hash)!=tabla.end()){//si esta dentro o no
				return hash;
			}
			else {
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


class AEstrella
{
	// arbol de búsqueda
private:
	struct Nodo
	{
		Estado estado;
		int g; // sus movimientos/costo
		int h; // heuristica
		int padre;
		Posicion movinto; // la casilla que se movió
	};

	struct EntraCola
	{
		int f;
		int h;
		int idx;

		// cola de prioridad saca el mayor, aquí el menor es prioridad el de arriba es el menor
		bool operator<(const EntraCola &otra) const
		{
			if (f != otra.f)
				return f > otra.f;
			if (h != otra.h)
				return h > otra.h;
			return idx < otra.idx;
		}
	};

	const Heuristica *heuris;

//convierte el tablero en un numero unico (la misma idea que usa TablaHash) para identificar el estado
	static int codificarEstado(const Estado &estado) {
		int clave = 0;
		for (int i = 0; i < 3; i++)
			for (int j = 0; j < 3; j++)
				clave = clave * 10 + estado.m[i][j]; // 9 digitos como maximo, cabe en un int
		return clave;
	}

	// crea los estados que resultan de mover el espacio vacio (arriba, abajo, izquierda, derecha) del nodo padre
	void generarSucesores(const std::vector<Nodo> &nodos, int idxPadre, const Estado &meta, std::vector<Nodo> &sucesores) const {
		sucesores.clear();
		const Nodo &padre = nodos[idxPadre];
		Posicion vacio = padre.estado.buscarVacio();
		int dFil[4] = {-1, 1, 0, 0}; // arriba, abajo, izquierda, derecha
		int dCol[4] = {0, 0, -1, 1};

		for (int k = 0; k < 4; k++) {
			int nuevaFil = vacio.fil + dFil[k]; // casilla de al lado de la vacía, es la ficha que se puede mover
			int nuevaCol = vacio.col + dCol[k];
			if (nuevaFil < 0 || nuevaFil > 2 || nuevaCol < 0 || nuevaCol > 2)
				continue; // se sale del tablero, ese movimiento no existe

			Nodo hijo;
			hijo.estado = padre.estado;
			std::swap(hijo.estado.m[vacio.fil][vacio.col], hijo.estado.m[nuevaFil][nuevaCol]);
			hijo.g = padre.g + 1; // un movimiento mas que el padre
			hijo.h = heuris->calcular(hijo.estado, meta);
			hijo.padre = idxPadre;
			hijo.movinto = {nuevaFil, nuevaCol}; // casilla de la ficha que se movió
			sucesores.push_back(hijo);
		}
	}
	
// recorre los padres desde el nodo idxFinal hasta la raiz y guarda el camino en orden de inicio a fin volteandolo al terminar 
	// el camino pues es el camino jeje, los movimientos son las casillas movidas en cada movimiento 
	void reconstruirCamino(const std::vector<Nodo> &nodos, int idxFinal, std::vector<Estado> &camino, std::vector<Posicion> &movimientos) const {
		camino.clear();
		movimientos.clear();
		if (idxFinal < 0 || idxFinal >= (int)nodos.size())
			return; // indice invalido, no hay camino

		for (int i = idxFinal; i != -1; i = nodos[i].padre) {
			camino.push_back(nodos[i].estado);
			if (nodos[i].padre != -1) // la raiz no vino de ningun movimiento
				movimientos.push_back(nodos[i].movinto);
		}
		// se armó de atras hacia adelante, entonces lo volteamos
		std::reverse(camino.begin(), camino.end());
		std::reverse(movimientos.begin(), movimientos.end());
	}
	int buscar(const Estado &inicio, const Estado &meta, int maxProfund, std::vector<Nodo> &nodos, int &expandidos, bool &encontroMeta) const {
		nodos.clear();
		expandidos = 0;
		encontroMeta = false;
		nodos.push_back({inicio, 0, heuris->calcular(inicio, meta), -1, {-1, -1}});
		std::priority_queue<EntraCola>abiertos;
		std::unordered_map<int,int>mejorG;//para cada estado va a ser lo que hemos tenido
		std::vector<Nodo>sucesores;
		abiertos.push({nodos[0].g+nodos[0].h,nodos[0].h,0});
		mejorG[codificarEstado(inicio)]=0;
		while(!abiertos.empty()){
			EntraCola actualCola=abiertos.top();
			abiertos.pop();
			int idxActual=actualCola.idx;
			if(nodos[idxActual].estado==meta){
				encontroMeta=true;
				return idxActual;
			}
			generarSucesores(nodos,idxActual,meta,sucesores);
			expandidos++;
			//aqui en teoria ya tenemos de q lo que podria ser bien
			for(const Nodo&hijo:sucesores ){
				if(maxProfund>0&&hijo.g>maxProfund){
					continue;
				}
			if(mejorG.find(codificarEstado(hijo.estado))==mejorG.end()||hijo.g<mejorG[codificarEstado(hijo.estado)]){
				mejorG[codificarEstado(hijo.estado)]=hijo.g;
				nodos.push_back(hijo);
				int indexHijo=nodos.size()-1;
				abiertos.push({hijo.g+hijo.h,hijo.h,indexHijo});
			}
			}

		}

		return -1;

	}

	public:
		AEstrella(const Heuristica *heuris) : heuris(heuris){}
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

	void cargarTablero()
	{ // funcion lista para usarse que cera un tablero que se puede resolver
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
	int getValor(int fila, int columna)const
	{ // funcion que nos va a servir para el swap y saber si es =0}
		return tablero.m[fila][columna];
	}
	Estado GetEstado()const{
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

int main()
{
	const sf::Color colorFondo=sf::Color(224,140,138);//color salmon para que sea el fondo
	const sf::Color colorRecuadros=sf::Color(162, 68, 59); // color más oscuro para el título
	sf::RenderWindow window(sf::VideoMode({1450, 1200}), "Proyectiiiiiiiiiiiin");
	window.setFramerateLimit(60);
	while (window.isOpen())
	{
		while (const std::optional event = window.pollEvent())
		{
			if (event->is<sf::Event::Closed>())
			{
				window.close();
			}
		}

		window.clear(colorFondo);
		// Aquí puedes dibujar el tablero y las piezas del 8-puzzle
		window.display();
	}
	return 0;
}