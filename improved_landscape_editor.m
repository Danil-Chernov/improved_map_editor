function terrain_brush_gui()
    % TERRAIN_BRUSH_GUI  Генератор реалистичного ландшафта по маскам местности
    % Версия с более крутыми склонами для низины и гор.
    % Рисование кистями «Низина», «Равнина», «Холмы», «Горы» на мини‑карте
    % и создание heightmap с характерным рельефом для каждой зоны.
    % Результат сохраняется как 32‑битный Targa-файл.

    % ---------- Параметры ----------
    MINIMAP_SIZE = 256;                  % размер мини‑карты (пикселей)
    MAP_SIZES    = [16,32,48,64,80,96,112,128];
    MAX_HEIGHT   = 8000;                 % максимальная высота в единицах игры
    SEA_LEVEL    = 0.5;                  % уровень равнины (0..1)
    BRUSH_RADIUS = 8;                    % радиус кисти

    % Описание типов: {название, базовая высота (не используется для масок), цвет [R G B]}
    terrainTypes = {
        'Низина',  0.15, [0.2 0.2 0.6];
        'Равнина', 0.5,  [0.5 0.8 0.3];
        'Холмы',   0.7,  [0.9 0.8 0.3];
        'Горы',    0.95, [0.7 0.5 0.1]
    };
    currentTerrain = 2;   % по умолчанию «Равнина»

    % Мини‑карта хранит индекс типа (1…4), а не высоту
    miniMap = ones(MINIMAP_SIZE, MINIMAP_SIZE, 'uint8') * 2;   % всё равнина
    miniMapRGB = zeros(MINIMAP_SIZE, MINIMAP_SIZE, 3);

    % ---------- Интерфейс ----------
    fig = figure('Name','Генератор ландшафта','NumberTitle','off',...
                 'Position',[200,150,800,600],...
                 'MenuBar','none','ToolBar','none',...
                 'CloseRequestFcn',@closeFig);

    toolPanel = uipanel('Parent',fig,'Units','pixels',...
                        'Position',[620,30,160,520],...
                        'Title','Инструменты','FontSize',10);

    ax = axes('Parent',fig,'Units','pixels','Position',[30,40,560,520]);
    imH = image(ax, miniMapRGB);
    axis(ax,'equal','tight'); title(ax,'Мини‑карта ландшафта');
    set(ax,'XTick',[],'YTick',[]);

    % Кнопки выбора кисти
    uicontrol('Parent',toolPanel,'Style','text',...
              'String','Кисти:','FontSize',10,'FontWeight','bold',...
              'Position',[10,470,140,20]);
    for i = 1:size(terrainTypes,1)
        uicontrol('Parent',toolPanel,'Style','pushbutton',...
                  'String',terrainTypes{i,1},...
                  'Position',[10,430-(i-1)*35,140,30],...
                  'BackgroundColor',terrainTypes{i,3},...
                  'ForegroundColor','white','FontWeight','bold',...
                  'Callback',@(~,~) setTerrain(i));
    end

    % Радиус кисти
    uicontrol('Parent',toolPanel,'Style','text',...
              'String','Радиус кисти:','Position',[10,250,140,20]);
    radiusEdit = uicontrol('Parent',toolPanel,'Style','edit',...
                           'String',num2str(BRUSH_RADIUS),...
                           'Position',[10,225,140,25],...
                           'Callback',@(src,~) updateRadius(src));

    % Параметры карты
    uicontrol('Parent',toolPanel,'Style','text',...
              'String','Размер карты:','Position',[10,190,140,20]);
    mapSizePopup = uicontrol('Parent',toolPanel,'Style','popupmenu',...
                             'String',cellstr(num2str(MAP_SIZES')),...
                             'Value',4,...
                             'Position',[10,165,140,22]);
    uicontrol('Parent',toolPanel,'Style','text',...
              'String','Max Height:','Position',[10,140,140,20]);
    maxHeightEdit = uicontrol('Parent',toolPanel,'Style','edit',...
                              'String',num2str(MAX_HEIGHT),...
                              'Position',[10,115,140,25]);

    % Действия
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
              'String','Сгенерировать TGA',...
              'Position',[10,70,140,30],...
              'BackgroundColor',[0.7,1,0.7],...
              'Callback',@(~,~) generateTGA());
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
              'String','Очистить всё',...
              'Position',[10,35,140,30],...
              'BackgroundColor',[1,0.8,0.8],...
              'Callback',@(~,~) clearMiniMap());

    % ---------- Внутренние функции ----------
    function setTerrain(idx)
        currentTerrain = idx;
    end

    function updateRadius(src)
        val = str2double(get(src,'String'));
        if ~isnan(val) && val>0, BRUSH_RADIUS = round(val); end
    end

    function clearMiniMap()
        miniMap(:) = 2;   % равнина
        updateMiniMapRGB();
    end

    function updateMiniMapRGB()
        miniMapRGB(:) = 0;
        for t = 1:size(terrainTypes,1)
            mask = (miniMap == t);
            for c = 1:3
                tmp = miniMapRGB(:,:,c);
                tmp(mask) = terrainTypes{t,3}(c);
                miniMapRGB(:,:,c) = tmp;
            end
        end
        set(imH,'CData',miniMapRGB);
    end

    % ----- Рисование мышью -----
    set(fig,'WindowButtonDownFcn',@startDraw);
    set(fig,'WindowButtonUpFcn',@stopDraw);
    drawing = false;

    function startDraw(~,~)
        if ~isMouseInAxes(), return; end
        drawing = true;
        set(fig,'WindowButtonMotionFcn',@drawBrush);
        drawBrush();
    end

    function stopDraw(~,~)
        drawing = false;
        set(fig,'WindowButtonMotionFcn',[]);
    end

    function drawBrush(~,~)
        if ~drawing, return; end
        cp = get(ax,'CurrentPoint');
        x = round(cp(1,1)); y = round(cp(1,2));
        if x<1 || x>MINIMAP_SIZE || y<1 || y>MINIMAP_SIZE, return; end
        [xx,yy] = meshgrid(1:MINIMAP_SIZE,1:MINIMAP_SIZE);
        dist = sqrt((xx-x).^2 + (yy-y).^2);
        mask = dist <= BRUSH_RADIUS;
        miniMap(mask) = currentTerrain;
        for c = 1:3
            tmp = miniMapRGB(:,:,c);
            tmp(mask) = terrainTypes{currentTerrain,3}(c);
            miniMapRGB(:,:,c) = tmp;
        end
        set(imH,'CData',miniMapRGB);
    end

    function res = isMouseInAxes()
        pos = get(ax,'CurrentPoint');
        x = pos(1,1); y = pos(1,2);
        xl = get(ax,'XLim'); yl = get(ax,'YLim');
        res = (x>=xl(1) && x<=xl(2) && y>=yl(1) && y<=yl(2));
    end

    % ========== ГЕНЕРАЦИЯ TGA ==========
    function generateTGA()
        idx = get(mapSizePopup,'Value');
        mapSize = MAP_SIZES(idx);
        maxH = str2double(get(maxHeightEdit,'String'));
        if isnan(maxH) || maxH<=0, maxH = MAX_HEIGHT; end

        % 1. Маски с индивидуальной сигмой размытия для каждого типа
        masks = cell(4,1);
        % Сигмы: Низина=6, Равнина=15, Холмы=12, Горы=6 – чтобы края были круче
        sigmaPerType = [6, 15, 12, 6];
        for i = 1:4
            raw = double(miniMap == i);
            masks{i} = imgaussfilt(raw, sigmaPerType(i));
        end
        % Нормализация масок
        sumMasks = sum(cat(3, masks{:}), 3);
        sumMasks(sumMasks==0) = 1;
        for i = 1:4
            masks{i} = masks{i} ./ sumMasks;
        end

        % 2. Генерация рельефа для каждого типа с подправленными амплитудами
        heightMaps = cell(4,1);
        settings = {
            %{тип шума, базовая высота, амплитуда, октавы, начальная сигма}
            struct('type','basin',  'base',0.15, 'amp',0.20, 'octaves',4, 'sigma0',30);  % низина – чуть сильнее
            struct('type','normal', 'base',0.5,  'amp',0.04, 'octaves',5, 'sigma0',50);  % равнина
            struct('type','normal', 'base',0.7,  'amp',0.15, 'octaves',5, 'sigma0',25);  % холмы
            struct('type','ridge',  'base',0.9,  'amp',0.40, 'octaves',5, 'sigma0',12);  % горы – больше амплитуда
        };

        for i = 1:4
            s = settings{i};
            noise = zeros(MINIMAP_SIZE, MINIMAP_SIZE);
            for oct = 1:s.octaves
                raw = randn(MINIMAP_SIZE, MINIMAP_SIZE);
                sigma = s.sigma0 / oct;
                filtered = imgaussfilt(raw, sigma);
                amplitude = 0.5^(oct-1);
                noise = noise + filtered * amplitude;
            end
            noise = noise / (max(abs(noise(:))) + 1e-8);

            switch s.type
                case 'ridge'
                    noise = abs(noise);
                case 'basin'
                    noise = -abs(noise);
                otherwise
                    % оставляем как есть
            end

            heightMaps{i} = s.base + noise * s.amp;
            heightMaps{i} = max(0, min(1, heightMaps{i}));
        end

        % 3. Смешивание
        finalHeight = zeros(MINIMAP_SIZE, MINIMAP_SIZE);
        for i = 1:4
            finalHeight = finalHeight + heightMaps{i} .* masks{i};
        end

        % 4. Лёгкое сглаживание (опционально)
        finalHeight = imgaussfilt(finalHeight, 1.5);

        % 5. Масштабирование и сохранение
        targaSize = round(256 * (mapSize/16 + 2));
        if targaSize < 1
            errordlg('Размер карты слишком мал.','Ошибка'); return;
        end
        scaled = imresize(finalHeight, [targaSize, targaSize]);

        gray = uint8(scaled * 255);
        rgba = cat(3, gray, gray, gray, 255*ones(size(gray),'uint8'));

        [file, path] = uiputfile('*.tga','Сохранить Targa-файл');
        if isequal(file,0), return; end
        write_tga32(fullfile(path, file), rgba);
        msgbox(sprintf('Targa сохранён.\nРазмер: %dx%d\nИгровой размер: %d\nMax Height: %d',...
               targaSize, targaSize, mapSize, maxH), 'Успех');
    end

    function closeFig(~,~)
        delete(fig);
    end

    updateMiniMapRGB();
end

% ========== Функция записи TGA (32 бита) ==========
function write_tga32(filename, rgba)
    [height, width, ~] = size(rgba);
    header = zeros(1,18,'uint8');
    header(2) = 0;                 % no color map
    header(3) = 2;                 % uncompressed true‑color
    header(9:10) = 0;              % X‑origin
    header(11:12) = 0;             % Y‑origin
    wb = typecast(uint16(width),'uint8');
    hb = typecast(uint16(height),'uint8');
    header(13) = wb(1); header(14) = wb(2);
    header(15) = hb(1); header(16) = hb(2);
    header(17) = 32;               % bits per pixel
    header(18) = 8;                % alpha bits

    % Пиксели: нижняя строка → верхняя, слева направо, BGRA
    data = zeros(width * height * 4, 1, 'uint8');
    idx = 1;
    for y = height:-1:1
        for x = 1:width
            data(idx)   = rgba(y,x,3);   % B
            data(idx+1) = rgba(y,x,2);   % G
            data(idx+2) = rgba(y,x,1);   % R
            data(idx+3) = rgba(y,x,4);   % A
            idx = idx + 4;
        end
    end

    fid = fopen(filename, 'w', 'l');
    if fid == -1, error('Cannot create file %s', filename); end
    fwrite(fid, header, 'uint8');
    fwrite(fid, data, 'uint8');
    fclose(fid);
end