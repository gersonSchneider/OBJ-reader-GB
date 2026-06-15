# Trabalho Grau A OBJ reader

Gerson Schneider

### Pré-requisitos
* **Compilador C++**: G++ (MinGW)
* **Bibliotecas**: GLFW3 e GLAD
* **Arquivos de Recursos**: Os arquivos `shader.vert`, `shader.frag`, `suzanne.obj` e `cube.obj` devem estar na root.
* **Build.bat**: Cria o executavel.

### Utilização
Tecla TAB: Alterna a seleção entre os objetos da cena de forma cíclica (Suzanne -> Cubo -> Suzanne)
Para alterar os .obj carregados, é necessário alterar o código a partir da linha 112 do main.cpp.

1. Translação (Mover)
Segure a tecla [T] (Translation) e utilize:

[Seta Para Cima] / [Seta Para Baixo]: Move o objeto para Cima ou para Baixo (Eixo Y).

[Seta Para Esquerda] / [Seta Para Direita]: Move o objeto para a Esquerda ou para a Direita (Eixo X).

2. Rotação (Girar)
Segure a tecla [R] (Rotation) e utilize:

[Seta Para Cima]: Rotaciona no eixo X

[Seta Para Baixo]: Rotaciona no eixo Z.

[Seta Para Esquerda]: Rotaciona no eixo Y.

3. Escala (Redimensionar)
Segure a tecla [Y] (Modificador de Escala) e utilize:

[Seta Para Cima] / [Seta Para Baixo]: Aumenta ou diminui o tamanho no eixo Y.

[Seta Para Direita] / [Seta Para Esquerda]: Aumenta ou diminui o tamanho no eixo X.

[Z] / [X]: Aumenta ou diminui o tamanho no eixo Z.

[+] / [-]: Realiza a Escala Uniforme (aumenta ou diminui o objeto inteiro proporcionalmente).


# OBS
ChatGPT foi utilizado para auxiliar na identação do código, na identificação e correção de conflitos entre o arquivo principal (main) e os shaders, além da geração de arquivos auxiliares como tasks.json e build.bat. Erros de português e formatação do README também foram corrigidos com ajuda de IA.