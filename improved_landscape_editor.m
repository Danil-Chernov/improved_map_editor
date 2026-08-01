function terrain_editor_gui()
    % TERRAIN_EDITOR_GUI  Редактор ландшафта на основе слоёв
    %   Каждый слой задаёт маску, высоту и стиль рельефа.
    %   Фоновый шум стилей придаёт характер зонам (равнина – рябь,
    %   холмы – мягкие волны, горы – хребты). Склоновый шум создаёт
    %   горные отроги на любом перепаде высот, управляется параметром
    %   «Сила горного перехода». Ширина всех переходов задаётся
    %   сигмой размытия масок.

    % ---------- константы ----------
    MINIMAP_SIZE  = 256;
    MAP_SIZES     = [16,32,48,64,80,96,112,128];
    BASE_MAP_SIZE = 64;
    MAX_HEIGHT    = 8000;
    BRUSH_RADIUS  = 8;

    % стили рельефа
    styles = {...
        'Горы',    'mountain', [0.7 0.5 0.1];
        'Холмы',   'hill',     [0.9 0.8 0.3];
        'Равнина', 'plain',    [0.5 0.8 0.3];
        'Низина',  'basin',    [0.2 0.2 0.6];
        };
    styleNames   = styles(:,1);
    styleIds     = styles(:,2);
    styleColors  = cat(1, styles{:,3});

    % ---------- данные слоёв ----------
    layers = struct('mask', {}, 'height', {}, 'style', {}, 'name', {}, 'color', {});
    defaultLayer = struct(...
        'mask', false(MINIMAP_SIZE, MINIMAP_SIZE), ...
        'height', 0.5, ...
        'style', 'plain', ...
        'name', 'Равнина', ...
        'color', styleColors(3,:));
    layers(end+1) = defaultLayer;
    currentLayer = 1;
    paintMode = 'paint';

    % ---------- фигура ----------
    fig = figure('Name','Редактор ландшафта (слои)','NumberTitle','off',...
                 'Position',[100,80,1100,720],...
                 'MenuBar','none','ToolBar','none',...
                 'CloseRequestFcn',@closeFig);

    toolPanel = uipanel('Parent',fig,'Units','pixels',...
                        'Position',[640,30,440,650],...
                        'Title','Инструменты','FontSize',10);

    ax = axes('Parent',fig,'Units','pixels','Position',[30,40,580,580]);
    imH = image(ax, zeros(MINIMAP_SIZE, MINIMAP_SIZE, 3));
    axis(ax,'equal','tight'); title(ax,'Мини‑карта');
    set(ax,'XTick',[],'YTick',[]);

    theta = linspace(0,2*pi,200);
    CENTER = MINIMAP_SIZE/2;
    hold(ax,'on');
    circleH = plot(ax, CENTER + CENTER*cos(theta), CENTER + CENTER*sin(theta), ...
                   'Color',[1 1 1 0.6],'LineWidth',1.5,'LineStyle','--');

    % ---------- элементы управления ----------
    yPos = 620;  % верхний отступ

    % размер карты
    mapSizePopup = uicontrol('Parent',toolPanel,'Style','popupmenu',...
        'String',cellstr(num2str(MAP_SIZES')),...
        'Value',4,...
        'Position',[10, yPos-20, 80, 22],...
        'Callback',@(~,~) updateCircle());
    updateCircle();

    % список слоёв
    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Слои:','FontSize',10,'FontWeight','bold',...
        'Position',[10, yPos-50, 100,20]);
    layerListbox = uicontrol('Parent',toolPanel,'Style','listbox',...
        'String',{layers.name},'Value',1,...
        'Position',[10, yPos-250, 180, 190],...
        'Callback',@onSelectLayer);
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Добавить','Position',[10, yPos-275, 60,25],...
        'Callback',@addLayer);
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Удалить','Position',[75, yPos-275, 60,25],...
        'Callback',@deleteLayer);

    % свойства активного слоя
    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Высота (0-1):','Position',[10, yPos-300, 100,15]);
    heightEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String','0.5','Position',[10, yPos-320, 80,25],...
        'Callback',@onHeightChange);

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Стиль:','Position',[10, yPos-345, 80,15]);
    stylePopup = uicontrol('Parent',toolPanel,'Style','popupmenu',...
        'String',styleNames,'Value',3,...
        'Position',[10, yPos-365, 80,22],...
        'Callback',@onStyleChange);

    % инструменты рисования
    paintToggle = uicontrol('Parent',toolPanel,'Style','togglebutton',...
        'String','Кисть','Value',1,...
        'Position',[200, yPos-100, 70,25],...
        'Callback',@(src,~) setPaintMode(src,'paint'));
    eraseToggle = uicontrol('Parent',toolPanel,'Style','togglebutton',...
        'String','Ластик','Value',0,...
        'Position',[275, yPos-100, 70,25],...
        'Callback',@(src,~) setPaintMode(src,'erase'));

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Радиус:','Position',[200, yPos-130, 80,15]);
    radiusEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String',num2str(BRUSH_RADIUS),...
        'Position',[200, yPos-150, 70,25],...
        'Callback',@(src,~) updateRadius(src));

    % глобальные параметры генерации
    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Сигма перехода σ:','Position',[200, yPos-180, 120,15]);
    sigmaEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String','45',...          % значение по умолчанию
        'Position',[200, yPos-200, 70,25]);

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Сила горного перехода:','Position',[200, yPos-230, 150,15]);
    ridgeStrengthEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String','1.0',...
        'Position',[200, yPos-250, 70,25]);

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Max Height (м):','Position',[200, yPos-280, 100,15]);
    maxHeightEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String',num2str(MAX_HEIGHT),...
        'Position',[200, yPos-300, 70,25]);

    % кнопки действий
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Сгенерировать TGA',...
        'Position',[200, yPos-350, 150,30],...
        'BackgroundColor',[0.7,1,0.7],...
        'Callback',@(~,~) generateTGA());
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Очистить маски',...
        'Position',[200, yPos-390, 150,30],...
        'BackgroundColor',[1,0.8,0.8],...
        'Callback',@(~,~) clearMasks());

    % ---------- инициализация ----------
    updateMinimapDisplay();
    updateLayerUI();

    set(fig,'WindowButtonDownFcn',@startDraw);
    set(fig,'WindowButtonUpFcn',@stopDraw);
    drawing = false;

    % ========== вложенные функции ==========

    function updateLayerUI()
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

    function updateMinimapDisplay()
        baseColor = [0.15 0.15 0.15];
        img = repmat(reshape(baseColor,1,1,3), MINIMAP_SIZE, MINIMAP_SIZE, 1);
        for i = 1:numel(layers)
            alpha = 0.4;
            if i == currentLayer, alpha = 1.0; end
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
        [xx,yy] = meshgrid(1:MINIMAP_SIZE,1:MINIMAP_SIZE);
        dist = sqrt((xx-x).^2 + (yy-y).^2);
        mask = dist <= BRUSH_RADIUS;
        if strcmp(paintMode,'paint')
            layers(currentLayer).mask(mask) = true;
            for i = 1:numel(layers)
                if i ~= currentLayer
                    layers(i).mask(mask) = false;
                end
            end
        else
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

    % ========== ГЕНЕРАЦИЯ TGA (новая архитектура) ==========
    function generateTGA()
        idx = get(mapSizePopup,'Value');
        mapSize = MAP_SIZES(idx);
        maxH = str2double(get(maxHeightEdit,'String'));
        if isnan(maxH) || maxH<=0, maxH = MAX_HEIGHT; end

        targaSize = round(256 * (mapSize/16 + 2));
        if targaSize < 1
            errordlg('Размер карты слишком мал.','Ошибка'); return;
        end

        % считываем глобальные параметры
        sigmaMask = str2double(get(sigmaEdit,'String'));
        if isnan(sigmaMask) || sigmaMask <= 0, sigmaMask = 12; end

        ridgeStrength = str2double(get(ridgeStrengthEdit,'String'));
        if isnan(ridgeStrength), ridgeStrength = 1; end
        ridgeStrength = max(0, min(1, ridgeStrength));

        % прогресс-бар
        hWait = waitbar(0, 'Генерация ландшафта...', 'Name', 'Генератор');

        % ---------- 1. Размытые маски и базовая высота ----------
        waitbar(0.1, hWait, 'Вычисление базовой высоты...');
        numLayers = numel(layers);
        maskBlurred = cell(numLayers,1);
        sumW = zeros(targaSize, targaSize);

        for i = 1:numLayers
            raw = double(layers(i).mask);
            rawBig = imresize(raw, [targaSize, targaSize], 'bilinear');
            maskBlurred{i} = imgaussfilt(rawBig, sigmaMask);
            sumW = sumW + maskBlurred{i};
        end
        sumW = max(sumW, 1e-8);

        baseHeight = zeros(targaSize, targaSize);
        for i = 1:numLayers
            baseHeight = baseHeight + maskBlurred{i} * layers(i).height;
        end
        baseHeight = baseHeight ./ sumW;

        % ---------- 2. Веса стилей ----------
        waitbar(0.3, hWait, 'Подготовка весов стилей...');
        plainWeight = zeros(targaSize, targaSize);
        hillWeight  = zeros(targaSize, targaSize);
        mountWeight = zeros(targaSize, targaSize);
        basinWeight = zeros(targaSize, targaSize);

        for i = 1:numLayers
            switch layers(i).style
                case 'plain'
                    plainWeight = plainWeight + maskBlurred{i};
                case 'hill'
                    hillWeight = hillWeight + maskBlurred{i};
                case 'mountain'
                    mountWeight = mountWeight + maskBlurred{i};
                case 'basin'
                    basinWeight = basinWeight + maskBlurred{i};
            end
        end
        % нормировка (не обязательна, но для единообразия)
        plainWeight = plainWeight ./ sumW;
        hillWeight  = hillWeight ./ sumW;
        mountWeight = mountWeight ./ sumW;
        basinWeight = basinWeight ./ sumW;

        % ---------- 3. Фоновые шумы стилей ----------
        waitbar(0.4, hWait, 'Генерация шума стилей...');

        % равнинный шум: слабый fBm (3 октавы, амплитуда ~2% от полной высоты)
        plainNoise = generateFbmNoise(targaSize, 30, 3, 5) * 0.02;

        % холмистый шум: fBm с большей амплитудой и искажением
        hillNoise  = generateFbmNoise(targaSize, 25, 4, 8) * 0.06;

        % горный шум: направленный ridge‑noise (как раньше)
        ridgeSigma0 = 45 * (mapSize / BASE_MAP_SIZE);
        ridgeWarp   = 10 * (mapSize / BASE_MAP_SIZE);
        mountainNoise = zeros(targaSize, targaSize);
        for d = 1:5
            angle = rand() * pi;
            mountainNoise = mountainNoise + generateDirectionalRidgeNoise(targaSize, ...
                ridgeSigma0, ridgeWarp, 4, angle);
        end
        mountainNoise = mountainNoise / (max(abs(mountainNoise(:)))+1e-8);
        mountainNoise = mountainNoise * 0.12;  % амплитуда горного фона

        % низинный шум: инвертированный fBm (отрицательная амплитуда)
        basinNoise = -generateFbmNoise(targaSize, 35, 3, 6) * 0.04;

        % смешиваем по весам стилей
        styleNoise = plainNoise .* plainWeight ...
                   + hillNoise  .* hillWeight ...
                   + mountainNoise .* mountWeight ...
                   + basinNoise .* basinWeight;

        % ---------- 4. Склоновый горный шум ----------
        waitbar(0.6, hWait, 'Расчёт склонового шума...');
        [gx, gy] = gradient(baseHeight);
        slope = sqrt(gx.^2 + gy.^2);
        slope = slope / (max(slope(:)) + 1e-8);

        % генерируем отдельный ridge‑noise для склонов
        slopeRidge = zeros(targaSize, targaSize);
        for d = 1:4
            angle = rand() * pi;
            slopeRidge = slopeRidge + generateDirectionalRidgeNoise(targaSize, ...
                ridgeSigma0*0.8, ridgeWarp*0.8, 3, angle);
        end
        slopeRidge = slopeRidge / (max(abs(slopeRidge(:)))+1e-8);
        % амплитуда склонового шума: зависит от крутизны и силы ridgeStrength
        slopeNoise = slopeRidge .* slope * 0.25 * ridgeStrength;

        % ---------- 5. Сборка финальной карты ----------
        waitbar(0.8, hWait, 'Сборка высоты...');
        finalHeight = baseHeight + styleNoise + slopeNoise;
        finalHeight = max(0, min(1, finalHeight));
        finalHeight = imgaussfilt(finalHeight, 0.4);

        waitbar(0.95, hWait, 'Сохранение...');
        gray = uint8(finalHeight * 255);
        rgba = cat(3, gray, gray, gray, 255*ones(size(gray),'uint8'));

        waitbar(1, hWait, 'Готово');
        pause(0.2);
        close(hWait);

        [file, path] = uiputfile('*.tga','Сохранить Targa-файл');
        if isequal(file,0), return; end
        write_tga32(fullfile(path, file), rgba);
        msgbox(sprintf('Targa сохранён.\nРазмер: %dx%d\nИгровой размер: %d\nMax Height: %d',...
               targaSize, targaSize, mapSize, maxH), 'Успех');
    end

    % ========== генераторы шума ==========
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

    function noise = generateFbmNoise(sz, sigma0, octaves, warpAmp)
        % Фрактальный броуновский шум (fBm) с искажением
        noise = zeros(sz, sz);
        for oct = 1:octaves
            raw = randn(sz, sz);
            sigma = sigma0 / oct;
            filtered = imgaussfilt(raw, sigma);
            noise = noise + filtered * (0.5^(oct-1));
        end
        if warpAmp > 0
            dx = imgaussfilt(randn(sz,sz), sigma0/2) * warpAmp;
            dy = imgaussfilt(randn(sz,sz), sigma0/2) * warpAmp;
            [X, Y] = meshgrid(1:sz, 1:sz);
            Xw = X + dx; Yw = Y + dy;
            noise = interp2(X, Y, noise, Xw, Yw, 'cubic', 0);
        end
        noise = noise / (max(abs(noise(:))) + 1e-8);
    end

    function closeFig(~,~)
        delete(fig);
    end
end

% ========== Запись 32-битного TGA ==========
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