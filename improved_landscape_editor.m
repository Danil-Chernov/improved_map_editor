function terrain_editor_gui()
    % TERRAIN_EDITOR_GUI  Редактор ландшафта на основе слоёв
    %   Каждый слой задаёт маску, абсолютную высоту и стиль рельефа.
    %   Позволяет рисовать маски кистью, настраивать переходы,
    %   генерировать TGA с идеальными горными склонами и отрогами.
    %   Добавлено управление шириной переходной зоны (σ).

    % ---------- константы ----------
    MINIMAP_SIZE  = 256;               % размер миникарты в пикселях
    MAP_SIZES     = [16,32,48,64,80,96,112,128];
    BASE_MAP_SIZE = 64;
    MAX_HEIGHT    = 8000;              % для информации в TGA
    BRUSH_RADIUS  = 8;                 % радиус кисти по умолчанию

    % стили рельефа и их параметры
    styles = {...
        'Горы',    'mountain', [0.7 0.5 0.1];
        'Холмы',   'hill',     [0.9 0.8 0.3];
        'Равнина', 'plain',    [0.5 0.8 0.3];
        'Низина',  'basin',    [0.2 0.2 0.6];
        };
    styleNames   = styles(:,1);
    styleIds     = styles(:,2);
    styleColors  = cat(1, styles{:,3});  % Nx3 RGB

    % ---------- данные слоёв ----------
    % массив структур: mask (256x256 logical), height, style (id), name, color
    layers = struct('mask', {}, 'height', {}, 'style', {}, 'name', {}, 'color', {});
    defaultLayer = struct(...
        'mask', false(MINIMAP_SIZE, MINIMAP_SIZE), ...
        'height', 0.5, ...
        'style', 'plain', ...
        'name', 'Равнина', ...
        'color', styleColors(3,:));
    layers(end+1) = defaultLayer;   % стартовый слой "равнина"
    currentLayer = 1;               % индекс активного слоя
    paintMode = 'paint';            % 'paint' или 'erase'

    % ---------- создание фигуры ----------
    fig = figure('Name','Редактор ландшафта (слои)','NumberTitle','off',...
                 'Position',[100,80,1050,680],...
                 'MenuBar','none','ToolBar','none',...
                 'CloseRequestFcn',@closeFig);

    % панель инструментов
    toolPanel = uipanel('Parent',fig,'Units','pixels',...
                        'Position',[620,30,400,600],...
                        'Title','Инструменты','FontSize',10);

    % оси для миникарты
    ax = axes('Parent',fig,'Units','pixels','Position',[30,40,560,560]);
    imH = image(ax, zeros(MINIMAP_SIZE, MINIMAP_SIZE, 3));
    axis(ax,'equal','tight'); title(ax,'Мини‑карта');
    set(ax,'XTick',[],'YTick',[]);

    % Создаём окружность границы генерируемой области
    theta = linspace(0,2*pi,200);
    CENTER = MINIMAP_SIZE / 2;
    hold(ax, 'on');
    circleH = plot(ax, CENTER + (CENTER)*cos(theta), CENTER + (CENTER)*sin(theta), ...
                   'Color',[1 1 1 0.6],'LineWidth',1.5,'LineStyle','--');

    % ---------- элементы управления ----------
    yPos = 560;  % начальная позиция сверху вниз внутри панели

    % Элемент выбора размера карты (создаётся раньше для updateCircle)
    mapSizePopup = uicontrol('Parent',toolPanel,'Style','popupmenu',...
                             'String',cellstr(num2str(MAP_SIZES')),...
                             'Value',4,...
                             'Position',[10, yPos-450, 80, 22],...
                             'Callback',@(~,~) updateCircle());

    % Обновить окружность (теперь mapSizePopup существует)
    updateCircle();

    % Остальные элементы управления
    uicontrol('Parent',toolPanel,'Style','text',...
              'String','Слои:','FontSize',10,'FontWeight','bold',...
              'Position',[10,yPos,100,20]);
    layerListbox = uicontrol('Parent',toolPanel,'Style','listbox',...
                             'String',{layers.name},...
                             'Value',1,...
                             'Position',[10,yPos-210,180,200],...
                             'Callback',@onSelectLayer);

    % добавить/удалить слой
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
              'String','Добавить',...
              'Position',[10,yPos-235,60,25],...
              'Callback',@addLayer);
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
              'String','Удалить',...
              'Position',[75,yPos-235,60,25],...
              'Callback',@deleteLayer);

    % высота слоя
    uicontrol('Parent',toolPanel,'Style','text',...
              'String','Высота (0-1):','Position',[10,yPos-260,100,15]);
    heightEdit = uicontrol('Parent',toolPanel,'Style','edit',...
                           'String','0.5',...
                           'Position',[10,yPos-280,80,25],...
                           'Callback',@onHeightChange);

    % стиль слоя
    uicontrol('Parent',toolPanel,'Style','text',...
              'String','Стиль:','Position',[10,yPos-305,80,15]);
    stylePopup = uicontrol('Parent',toolPanel,'Style','popupmenu',...
                           'String',styleNames,...
                           'Value',3,...   % default plain
                           'Position',[10,yPos-325,80,22],...
                           'Callback',@onStyleChange);

    % кнопки рисования / стирания
    paintToggle = uicontrol('Parent',toolPanel,'Style','togglebutton',...
                            'String','Кисть','Value',1,...
                            'Position',[10,yPos-355,70,25],...
                            'Callback',@(src,~) setPaintMode(src,'paint'));
    eraseToggle = uicontrol('Parent',toolPanel,'Style','togglebutton',...
                            'String','Ластик','Value',0,...
                            'Position',[85,yPos-355,70,25],...
                            'Callback',@(src,~) setPaintMode(src,'erase'));

    % радиус кисти
    uicontrol('Parent',toolPanel,'Style','text',...
              'String','Радиус:','Position',[10,yPos-380,80,15]);
    radiusEdit = uicontrol('Parent',toolPanel,'Style','edit',...
                           'String',num2str(BRUSH_RADIUS),...
                           'Position',[10,yPos-400,80,25],...
                           'Callback',@(src,~) updateRadius(src));

    % Ширина переходной зоны (сигма) – размещена справа от радиуса
    uicontrol('Parent',toolPanel,'Style','text',...
              'String','Ширина перехода σ:','Position',[200,yPos-380,120,15]);
    sigmaEdit = uicontrol('Parent',toolPanel,'Style','edit',...
                          'String','45',...
                          'Position',[200,yPos-400,80,25]);

    % Максимальная высота
    uicontrol('Parent',toolPanel,'Style','text',...
              'String','Max Height:','Position',[10,yPos-475,100,15]);
    maxHeightEdit = uicontrol('Parent',toolPanel,'Style','edit',...
                              'String',num2str(MAX_HEIGHT),...
                              'Position',[10,yPos-495,80,25]);

    % генерация и очистка
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
              'String','Сгенерировать TGA',...
              'Position',[10,yPos-530,150,30],...
              'BackgroundColor',[0.7,1,0.7],...
              'Callback',@(~,~) generateTGA());
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
              'String','Очистить маски',...
              'Position',[10,yPos-565,150,30],...
              'BackgroundColor',[1,0.8,0.8],...
              'Callback',@(~,~) clearMasks());

    % ---------- инициализация ----------
    updateMinimapDisplay();
    updateLayerUI();

    % ---------- коллбеки мыши ----------
    set(fig,'WindowButtonDownFcn',@startDraw);
    set(fig,'WindowButtonUpFcn',@stopDraw);
    drawing = false;

    % ========== вложенные функции ==========

    function updateLayerUI()
        % обновить список и значения полей под активный слой
        set(layerListbox,'String',{layers.name},'Value',currentLayer);
        set(heightEdit,'String',num2str(layers(currentLayer).height));
        styleIdx = find(strcmp(styleIds, layers(currentLayer).style));
        if isempty(styleIdx), styleIdx = 3; end
        set(stylePopup,'Value',styleIdx);
    end

    function onSelectLayer(~,~)
        currentLayer = get(layerListbox,'Value');
        if currentLayer > numel(layers)
            currentLayer = numel(layers);
            set(layerListbox,'Value',currentLayer);
        end
        updateLayerUI();
        updateMinimapDisplay();
    end

    function addLayer(~,~)
        newName = sprintf('Слой %d', numel(layers)+1);
        newLayer = struct(...
            'mask', false(MINIMAP_SIZE, MINIMAP_SIZE), ...
            'height', 0.5, ...
            'style', 'plain', ...
            'name', newName, ...
            'color', styleColors(3,:));
        layers(end+1) = newLayer;
        currentLayer = numel(layers);
        updateLayerUI();
        updateMinimapDisplay();
    end

    function deleteLayer(~,~)
        if numel(layers) <= 1
            errordlg('Должен остаться хотя бы один слой.','Ошибка');
            return;
        end
        layers(currentLayer) = [];
        if currentLayer > numel(layers)
            currentLayer = numel(layers);
        end
        updateLayerUI();
        updateMinimapDisplay();
    end

    function onHeightChange(src,~)
        val = str2double(get(src,'String'));
        if ~isnan(val) && val>=0 && val<=1
            layers(currentLayer).height = val;
        else
            set(src,'String',num2str(layers(currentLayer).height));
        end
        updateMinimapDisplay();
    end

    function onStyleChange(src,~)
        idx = get(src,'Value');
        layers(currentLayer).style = styleIds{idx};
        layers(currentLayer).color = styleColors(idx,:);
        updateMinimapDisplay();
    end

    function setPaintMode(src, mode)
        paintMode = mode;
        set(paintToggle,'Value',strcmp(mode,'paint'));
        set(eraseToggle,'Value',strcmp(mode,'erase'));
    end

    function updateRadius(src)
        val = str2double(get(src,'String'));
        if ~isnan(val) && val>0
            BRUSH_RADIUS = round(val);
        else
            set(src,'String',num2str(BRUSH_RADIUS));
        end
    end

    function clearMasks()
        for i = 1:numel(layers)
            layers(i).mask(:) = false;
        end
        updateMinimapDisplay();
    end

    function updateCircle()
        idx = get(mapSizePopup,'Value');
        mapSize = MAP_SIZES(idx);
        r = (mapSize / (mapSize + 32)) * (MINIMAP_SIZE/2);
        set(circleH,'XData', CENTER + r*cos(theta), ...
                    'YData', CENTER + r*sin(theta));
    end

    % ====== отрисовка миникарты ======
    function updateMinimapDisplay()
        % композитинг всех слоёв с прозрачностью
        baseColor = [0.15 0.15 0.15];  % фон
        img = repmat(reshape(baseColor,1,1,3), MINIMAP_SIZE, MINIMAP_SIZE, 1);
        for i = 1:numel(layers)
            alpha = 0.4;
            if i == currentLayer
                alpha = 1.0;
            end
            mask = layers(i).mask;
            col = layers(i).color;
            for c = 1:3
                chan = img(:,:,c);
                chan(mask) = (1-alpha)*chan(mask) + alpha*col(c);
                img(:,:,c) = chan;
            end
        end
        set(imH,'CData',img);
    end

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
        [xx,yy] = meshgrid(1:MINIMAP_SIZE, 1:MINIMAP_SIZE);
        dist = sqrt((xx-x).^2 + (yy-y).^2);
        mask = dist <= BRUSH_RADIUS;

        if strcmp(paintMode,'paint')
            % активный слой получает маску, остальные очищаются
            layers(currentLayer).mask(mask) = true;
            for i = 1:numel(layers)
                if i ~= currentLayer
                    layers(i).mask(mask) = false;
                end
            end
        else % ластик
            % удаляем маску активного слоя
            layers(currentLayer).mask(mask) = false;
        end
        updateMinimapDisplay();
    end

    function res = isMouseInAxes()
        pos = get(ax,'CurrentPoint');
        x = pos(1,1); y = pos(1,2);
        xl = get(ax,'XLim'); yl = get(ax,'YLim');
        res = (x>=xl(1) && x<=xl(2) && y>=yl(1) && y<=yl(2));
    end

    % ========== ГЕНЕРАЦИЯ TGA (с управляемой шириной перехода) ==========
    function generateTGA()
        idx = get(mapSizePopup,'Value');
        mapSize = MAP_SIZES(idx);
        maxH = str2double(get(maxHeightEdit,'String'));
        if isnan(maxH) || maxH<=0, maxH = MAX_HEIGHT; end

        targaSize = round(256 * (mapSize/16 + 2));
        if targaSize < 1
            errordlg('Размер карты слишком мал.','Ошибка'); return;
        end

        % Читаем значение сигмы из поля ввода
        sigmaMask = str2double(get(sigmaEdit,'String'));
        if isnan(sigmaMask) || sigmaMask <= 0
            sigmaMask = 45;   % значение по умолчанию
        end

        % прогресс-бар
        hWait = waitbar(0, 'Генерация ландшафта...', 'Name', 'Генератор');

        % ---------- 1. Размытые маски слоёв и сборка базовой высоты ----------
        waitbar(0.1, hWait, 'Вычисление базовой высоты...');
        maskBlurred = cell(numel(layers),1);
        sumW = zeros(targaSize, targaSize);

        for i = 1:numel(layers)
            raw = double(layers(i).mask);
            rawBig = imresize(raw, [targaSize, targaSize], 'bilinear');
            maskBlurred{i} = imgaussfilt(rawBig, sigmaMask);  % <- используем sigmaMask
            sumW = sumW + maskBlurred{i};
        end
        sumW = max(sumW, 1e-8);

        baseHeight = zeros(targaSize, targaSize);
        for i = 1:numel(layers)
            baseHeight = baseHeight + maskBlurred{i} * layers(i).height;
        end
        baseHeight = baseHeight ./ sumW;

        % ---------- 2. Стиль «горы» для ridge-шума ----------
        waitbar(0.3, hWait, 'Подготовка стилей...');
        mountWeight = zeros(targaSize, targaSize);
        for i = 1:numel(layers)
            if strcmp(layers(i).style, 'mountain')
                mountWeight = mountWeight + maskBlurred{i};
            end
        end
        mountWeight = mountWeight ./ sumW;   % 0..1 плавно

        % ---------- 3. Направленный ridge-шум ----------
        ridgeSigma0 = 45 * (mapSize / BASE_MAP_SIZE);
        ridgeWarp   = 10 * (mapSize / BASE_MAP_SIZE);
        ridgeOctaves = 4;
        mountainNoise = zeros(targaSize, targaSize);
        for d = 1:5
            angle = rand() * pi;
            mountainNoise = mountainNoise + generateDirectionalRidgeNoise(targaSize, ...
                ridgeSigma0, ridgeWarp, ridgeOctaves, angle);
            waitbar(0.4 + 0.1*d, hWait, sprintf('Направленный шум %d/5',d));
        end
        mountainNoise = mountainNoise / (max(abs(mountainNoise(:)))+1e-8);

        % ---------- 4. Амплитуда хребтов (привязана к крутизне склона) ----------
        waitbar(0.8, hWait, 'Расчёт уклонов...');
        [gx, gy] = gradient(baseHeight);
        slope = sqrt(gx.^2 + gy.^2);
        slope = slope / (max(slope(:))+1e-8);
        ridgeAmplitude = 0.5 * slope .* mountWeight;  % ключевая формула

        % ---------- 5. Сборка финальной карты ----------
        finalNoise = mountainNoise .* ridgeAmplitude;
        finalHeight = baseHeight + finalNoise;
        finalHeight = max(0, min(1, finalHeight));
        finalHeight = imgaussfilt(finalHeight, 0.4);

        waitbar(0.95, hWait, 'Сохранение...');

        % ---------- 6. Подготовка RGBA ----------
        gray = uint8(finalHeight * 255);
        rgba = cat(3, gray, gray, gray, 255*ones(size(gray),'uint8'));

        waitbar(1, hWait, 'Готово');
        pause(0.2);
        close(hWait);

        % ---------- 7. Диалог сохранения ----------
        [file, path] = uiputfile('*.tga','Сохранить Targa-файл');
        if isequal(file,0), return; end
        write_tga32(fullfile(path, file), rgba);
        msgbox(sprintf('Targa сохранён.\nРазмер: %dx%d\nИгровой размер: %d\nMax Height: %d',...
               targaSize, targaSize, mapSize, maxH), 'Успех');
    end

    % -------- генераторы шума (из исходного скрипта) --------
    function noise = generateDirectionalRidgeNoise(sz, sigma0, warpAmp, octaves, angle)
        noise = zeros(sz, sz);
        for oct = 1:octaves
            raw = randn(sz, sz);
            sigma = sigma0 / oct;
            [dx, dy] = meshgrid(-2*ceil(sigma):2*ceil(sigma), -2*ceil(sigma):2*ceil(sigma));
            xr = dx*cos(angle) - dy*sin(angle);
            yr = dx*sin(angle) + dy*cos(angle);
            kernel = exp(-(xr.^2)/(2*(sigma*2)^2) - (yr.^2)/(2*sigma^2));
            kernel = kernel / sum(kernel(:));
            filtered = conv2(raw, kernel, 'same');
            noise = noise + filtered * (0.5^(oct-1));
        end
        if warpAmp > 0
            dx = imgaussfilt(randn(sz,sz), sigma0/2) * warpAmp;
            dy = imgaussfilt(randn(sz,sz), sigma0/2) * warpAmp;
            [X, Y] = meshgrid(1:sz, 1:sz);
            Xw = X + dx; Yw = Y + dy;
            noise = interp2(X, Y, noise, Xw, Yw, 'cubic', 0);
        end
        noise = abs(noise);
    end

    function closeFig(~,~)
        delete(fig);
    end
end

% ========== Запись 32-битного TGA (как в исходнике) ==========
function write_tga32(filename, rgba)
    [height, width, ~] = size(rgba);
    header = zeros(1,18,'uint8');
    header(2) = 0;
    header(3) = 2;
    wb = typecast(uint16(width),'uint8');
    hb = typecast(uint16(height),'uint8');
    header(13) = wb(1); header(14) = wb(2);
    header(15) = hb(1); header(16) = hb(2);
    header(17) = 32;
    header(18) = 8;

    data = zeros(width*height*4, 1, 'uint8');
    idx = 1;
    for y = height:-1:1
        for x = 1:width
            data(idx)   = rgba(y,x,3);
            data(idx+1) = rgba(y,x,2);
            data(idx+2) = rgba(y,x,1);
            data(idx+3) = rgba(y,x,4);
            idx = idx + 4;
        end
    end
    fid = fopen(filename, 'w', 'l');
    if fid == -1, error('Cannot create file %s', filename); end
    fwrite(fid, header, 'uint8');
    fwrite(fid, data, 'uint8');
    fclose(fid);
end